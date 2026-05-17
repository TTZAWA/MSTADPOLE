MSTADPOLE35_trimmed

This is an Arduino Uno-focused trim of MSTADPOLE3.5.

Primary memory cuts:
- Removed BootMenu/Admin/calibration menus.
- Removed RingBuffer and sorting/confirmation states.
- Removed ErrorSystem/StateMachine string tables and active error structs.
- Removed Probe/Clock/SD/Display C++ class hierarchy.
- Removed verbose diagnostics and animation.
- Avoided global Reading buffers; readings are stack-local.
- Logs CSV by streaming fields to SD instead of building a large CSV line buffer.

Runtime behavior:
- Logs pH, DO, TDS, flags to DATA.CSV every LOG_INTERVAL_MS.
- Shows rotating LCD pages.
- Serial commands: P pauses, R resumes.

Notes:
- Calibration now comes from Config.h constants.
- If you need field calibration, adjust PH_CAL_*, DO_CAL_*, and TDS_K_VALUE in Config.h.
- This package is structured as MSTADPOLE35/MSTADPOLE35.ino to avoid the dot in the previous sketch name.
