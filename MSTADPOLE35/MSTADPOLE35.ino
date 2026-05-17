#include "arduino_secrets.h"
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>
#include "Config.h"

/*
  MSTADPOLE35 trimmed Uno build

  Refactor goal: fit Arduino Uno limits:
    - 32256 bytes program storage
    - 2048 bytes SRAM

  Removed from MSTADPOLE3.5:
    - Boot/admin menu and password system
    - Ring buffer and sort/confirm states
    - ErrorSystem and StateMachine tables
    - Probe/Clock/SD/Display class hierarchy
    - Dancing tadpole animation
    - Verbose Serial diagnostics

  Retained:
    - pH, DO, and TDS analog collection
    - DS1307 timestamps
    - SD CSV logging
    - 16x2 I2C LCD display rotation
    - Pause/resume with P/R over Serial
*/

RTC_DS1307 rtc;
LiquidCrystal_I2C lcd(ADDR_LCD, LCD_COLS, LCD_ROWS);

bool sdOnline = false;
bool rtcOnline = false;
bool paused = false;
uint8_t page = 0;
uint32_t lastLog = 0;
uint32_t lastLcd = 0;
uint32_t cycles = 0;
bool haveReading = false;

struct Reading {
  uint32_t ts;
  float ph;
  float doMgL;
  float tds;
  uint8_t flags;
};

Reading lastReading;

#define FL_PH  0x01
#define FL_DO  0x02
#define FL_TDS 0x04

static float readVoltage(uint8_t pin) {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < ADC_SAMPLES; i++) {
    sum += analogRead(pin);
    delay(1);
  }
  return ((float)sum / (float)ADC_SAMPLES) * (ADC_VREF / ADC_RANGE);
}

static float readPH() {
  const float v = readVoltage(PIN_PH);
  float span = PH_CAL_V2 - PH_CAL_V1;
  if (span < 0.001f) span = 0.001f;
  return PH_CAL_PH1 + (v - PH_CAL_V1) * ((PH_CAL_PH2 - PH_CAL_PH1) / span);
}

static float readDO() {
  const float v = readVoltage(PIN_DO);
  float span = DO_CAL_V_SAT - DO_CAL_V_ZERO;
  if (span < 0.01f) span = 0.01f;
  return ((v - DO_CAL_V_ZERO) / span) * 8.26f; // 25 C saturation mg/L
}

static float readTDS() {
  const float v = readVoltage(PIN_TDS);
  const float vc = v / (1.0f + 0.02f * (TDS_TEMP - 25.0f));
  return (133.42f * vc * vc * vc - 255.86f * vc * vc + 857.39f * vc) * 0.5f * TDS_K_VALUE;
}

static void two(char *p, uint8_t v) {
  p[0] = char('0' + (v / 10));
  p[1] = char('0' + (v % 10));
}

static void four(char *p, uint16_t v) {
  p[0] = char('0' + ((v / 1000) % 10));
  p[1] = char('0' + ((v / 100) % 10));
  p[2] = char('0' + ((v / 10) % 10));
  p[3] = char('0' + (v % 10));
}

static void timestamp(char *buf, uint32_t ts) {
  DateTime dt(ts);
  four(buf, dt.year()); buf[4] = '-';
  two(buf + 5, dt.month()); buf[7] = '-';
  two(buf + 8, dt.day()); buf[10] = ' ';
  two(buf + 11, dt.hour()); buf[13] = ':';
  two(buf + 14, dt.minute()); buf[16] = ':';
  two(buf + 17, dt.second()); buf[19] = 0;
}

static void lcdLine(uint8_t row, const __FlashStringHelper *s) {
  lcd.setCursor(0, row);
  lcd.print(s);
}

static void lcdStatus(const __FlashStringHelper *a, const __FlashStringHelper *b) {
  lcd.clear();
  lcdLine(0, a);
  lcdLine(1, b);
}

static void writeHeaderIfNeeded() {
  if (!sdOnline) return;
  if (!SD.exists(SD_LOG_FILE)) {
    File f = SD.open(SD_LOG_FILE, FILE_WRITE);
    if (f) {
      f.print(F(SD_CSV_HEADER));
      f.close();
    }
  }
}

static void logReading(const Reading &r) {
  if (!sdOnline) return;
  File f = SD.open(SD_LOG_FILE, FILE_WRITE);
  if (!f) return;

  char ts[20];
  timestamp(ts, r.ts);
  f.print(ts); f.print(',');
  f.print(r.ph, 2); f.print(',');
  f.print(r.doMgL, 2); f.print(',');
  f.print(r.tds, 1); f.print(',');
  f.println(r.flags);
  f.close();
}

static void showReading(const Reading &r) {
  char b[20];
  lcd.clear();
  switch (page) {
    case 0:
      lcd.setCursor(0, 0); lcd.print(F("pH "));  lcd.print(r.ph, 2);
      lcd.setCursor(0, 1); lcd.print(F("DO "));  lcd.print(r.doMgL, 2); lcd.print(F(" mg/L"));
      break;
    case 1:
      lcd.setCursor(0, 0); lcd.print(F("TDS ")); lcd.print(r.tds, 1); lcd.print(F(" ppm"));
      lcd.setCursor(0, 1); lcd.print(F("Cycles ")); lcd.print(cycles);
      break;
    default:
      timestamp(b, r.ts);
      b[16] = 0;
      lcd.setCursor(0, 0); lcd.print(b);
      lcd.setCursor(0, 1); lcd.print(sdOnline ? F("SD OK") : F("SD OFF"));
      lcd.print(rtcOnline ? F(" RTC OK") : F(" RTC?"));
      break;
  }
}

static void collect(Reading &r) {
  r.ts = rtcOnline ? rtc.now().unixtime() : (millis() / 1000UL);
  r.flags = 0;

  r.ph = readPH();
  if (r.ph >= PH_MIN && r.ph <= PH_MAX) r.flags |= FL_PH;

  r.doMgL = readDO();
  if (r.doMgL >= DO_MIN && r.doMgL <= DO_MAX) r.flags |= FL_DO;

  r.tds = readTDS();
  if (r.tds >= TDS_MIN && r.tds <= TDS_MAX) r.flags |= FL_TDS;
}

void setup() {
  Serial.begin(BAUD_RATE);
  Wire.begin();

  lcd.init();
  lcd.backlight();
  lcdStatus(F("MSTADPOLE"), F("Starting"));

  rtcOnline = rtc.begin();
  if (rtcOnline && !rtc.isrunning()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  sdOnline = SD.begin(PIN_SD_CS);
  writeHeaderIfNeeded();

  lcdStatus(F("MSTADPOLE"), sdOnline ? F("SD online") : F("SD offline"));
  lastLog = millis() - LOG_INTERVAL_MS;
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'P' || c == 'p') paused = true;
    if (c == 'R' || c == 'r') paused = false;
  }

  if (paused) {
    if (millis() - lastLcd > DISPLAY_REFRESH_MS) {
      lcdStatus(F("PAUSED"), F("Send R resume"));
      lastLcd = millis();
    }
    return;
  }

  if (millis() - lastLog >= LOG_INTERVAL_MS) {
    collect(lastReading);
    haveReading = true;
    logReading(lastReading);
    showReading(lastReading);
    cycles++;
    lastLog = millis();
    lastLcd = millis();
    page = 1;

    Serial.print(F("pH=")); Serial.print(lastReading.ph, 2);
    Serial.print(F(" DO=")); Serial.print(lastReading.doMgL, 2);
    Serial.print(F(" TDS=")); Serial.print(lastReading.tds, 1);
    Serial.print(F(" flags=")); Serial.println(lastReading.flags, HEX);
  }

  if (haveReading && millis() - lastLcd > DISPLAY_REFRESH_MS) {
    showReading(lastReading);
    page = (page + 1) % 3;
    lastLcd = millis();
  }
}
