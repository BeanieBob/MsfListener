Changelog

## MsfListener [v1.0.0] - 2026-12-30

Added

* Initial release of MsfListener for decoding the 60 kHz MSF radio time signal from Anthorn, UK
* Timer-interrupt-driven (1 kHz) signal sampling with an adaptive hysteresis noise filter and support for inverted inputs
* Synchronous (blocking) and asynchronous (non-blocking) acquisition modes via grab() and hasJustCompleted()
* Configurable hardware I/O pins for receiver module power control (setEnablePin), filtered signal output (setMonitorPin), and minute-marker synchronization pulses (setSyncPin)
* Multiple decoded time and date output formats: MsfData struct (getData()), standard C tm (getTimeInfo()), TimeLib tmElements_t (getTmElements()), and UTC Unix epoch time_t (getEpochTimestamp())
* Parity validation and diagnostic status reporting (getTrackingStatus(), getPacketErrorCode(), getAttemptNumber(), getCleanedSignal())
* Helper namespaces DateUtility and DateConversion for timezone-safe date math and format conversions
* Multi-architecture support for avr (Uno, Nano, Mega), megaavr (ATtiny1624), and esp32 (ESP32 Devkit V1)
* Example sketches demonstrating Serial output and DS3231 Real Time Clock integration

[v1.0.0]: https://github.com/BeanieBob/MsfListener/releases/tag/v1.0.0