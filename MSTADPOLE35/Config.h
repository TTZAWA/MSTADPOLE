
#pragma once

#ifndef CONFIG_H
#define CONFIG_H

// ============================================================
//  M.S.T.A.D.P.O.L.E.
//  Marine Sensor Technology for Aquatic Data,
//  Parameter, Observation, and Logging Equipment
//
//  Hardware: Arduino Uno R3
//
//  Probes (ALL ANALOG -- no UART, no EZO I2C):
//    pH  : Teyleten Robot DB7        -> A0
//    DO  : DFRobot Analog DO SEN0237 -> A1
//    TDS : CQrobot TDS Sensor        -> A2
//
//  Modules:
//    RTC : DS1307  -> I2C (A4=SDA, A5=SCL)
//    LCD : 16x2 I2C backpack         -> I2C (A4=SDA, A5=SCL)
//    SD  : SPI module -> CS=10, MOSI=11, MISO=12, SCK=13
//
//  NO salinity probe. NO separate temp probe.
//  DO temp compensation uses fixed 25C (see note in ProbeDO).
// ============================================================

#ifndef ARDUINO_AVR_UNO
  #error "MSTADPOLE targets Arduino Uno. Set Tools -> Board -> Arduino Uno."
#endif

#define SYSTEM_NAME     "MSTADPOLE"
#define SYSTEM_VERSION  "1.0.0"
#define BAUD_RATE       9600

// ââ Analog probe inputs ââââââââââââââââââââââââââââââââââââââ
#define PIN_PH          A0
#define PIN_DO          A1
#define PIN_TDS         A2
// A3 reserved for optional NTC thermistor (future expansion)
// A4 = SDA, A5 = SCL (reserved by Wire library)

// ââ SD card (SPI) âââââââââââââââââââââââââââââââââââââââââââ
#define PIN_SD_CS       10
// MOSI=11, MISO=12, SCK=13 (Uno hardware SPI, fixed)

// ââ I2C addresses âââââââââââââââââââââââââââââââââââââââââââ
#define ADDR_LCD        0x27    // 16x2 I2C backpack
#define ADDR_RTC        0x68    // DS1307

// ââ LCD âââââââââââââââââââââââââââââââââââââââââââââââââââââ
#define LCD_COLS        16
#define LCD_ROWS        2

// ââ ADC reference âââââââââââââââââââââââââââââââââââââââââââ
#define ADC_VREF        5.0f
#define ADC_RANGE       1024.0f

// ââ pH calibration (DB7 sensor) âââââââââââââââââââââââââââââ
// DB7 outputs ~2.5V at pH 7.0, ~59.16mV/pH unit (Nernst slope)
// Two-point cal: measure voltage at two known pH buffer solutions
// Defaults are ideal -- calibrate via boot menu for accuracy.
#define PH_CAL_V1       2.032f   // voltage at pH buffer 1 (default: 4.0)
#define PH_CAL_PH1      4.0f     // pH of buffer 1
#define PH_CAL_V2       2.504f   // voltage at pH buffer 2 (default: 7.0)
#define PH_CAL_PH2      7.0f     // pH of buffer 2
// Slope (V/pH) is computed from above two points at runtime.

// ââ DO calibration (DFRobot SEN0237) ââââââââââââââââââââââââ
// Calibrated at atmospheric O2 (air-saturated water at 25C).
// V_sat is the voltage at 100% saturation. Zero cal = V at 0 DO.
#define DO_CAL_V_SAT    1.600f   // factory default (V at saturation)
#define DO_CAL_V_ZERO   0.000f   // voltage at 0 DO (sodium sulfite)
// DO at 25C air-saturated = 8.26 mg/L. Temp comp is fixed 25C.
// For field accuracy, add NTC thermistor on A3 and update ProbeDO.
#define DO_TEMP_ASSUMED 25.0f    // assumed water temperature (C)

// ââ TDS (CQrobot) âââââââââââââââââââââââââââââââââââââââââââ
#define TDS_K_VALUE     1.0f     // calibration factor (1.0 = uncalibrated)
#define TDS_TEMP        25.0f    // assumed temperature for compensation

// ââ Sampling ââââââââââââââââââââââââââââââââââââââââââââââââ
// All analog probes: average this many ADC reads per measurement.
// Runs synchronously -- takes ~(SAMPLES * 1ms) per probe.
#define ADC_SAMPLES     32

// ââ Validation bounds ââââââââââââââââââââââââââââââââââââââââ
#define PH_MIN          0.0f
#define PH_MAX         14.0f
#define DO_MIN          0.0f
#define DO_MAX         20.0f
#define TDS_MIN         0.0f
#define TDS_MAX      1500.0f

// ââ Ring buffer âââââââââââââââââââââââââââââââââââââââââââââ
// 6 entries x ~36 bytes = 216 bytes (Uno has 2KB SRAM)
#define RING_BUFFER_SIZE  6

// ââ Timing (ms) âââââââââââââââââââââââââââââââââââââââââââââ
#define LOG_INTERVAL_MS         60000UL   // log every 60s
#define DISPLAY_REFRESH_MS       3000UL   // rotate LCD pages every 3s
#define BOOT_MENU_TIMEOUT_MS    30000UL
#define RETRY_DELAY_MS           1000UL
#define WATCHDOG_PET_INTERVAL    4000UL

// ââ Retry limits ââââââââââââââââââââââââââââââââââââââââââââ
#define MAX_SD_RETRIES      3
#define MAX_DISPLAY_RETRIES 2
#define MAX_SORT_RETRIES    2
#define MAX_PROBE_RETRIES   3

// ââ Admin ââââââââââââââââââââââââââââââââââââââââââââââââââââ
#define ADMIN_PASSWORD  "oysters"
#define ADMIN_PW_LEN    8

// ââ SD files ââââââââââââââââââââââââââââââââââââââââââââââââ
#define SD_LOG_FILE     "DATA.CSV"
#define SD_ERR_FILE     "ERR.LOG"
#define SD_CSV_HEADER   "timestamp,pH,DO_mgL,TDS_ppm,flags\r\n"

#endif // CONFIG_H
