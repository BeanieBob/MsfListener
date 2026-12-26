
#include <unity.h>
#include "MsfListener.h"
#include "DateConversion.h"
#include "RTClib.h"


#if defined(__AVR_ATmega168P__) || defined(__AVR_ATmega328P__)
const int8_t SIGNAL_PIN = 2;
const int8_t ENABLE_PIN = 5;
const int8_t MONITOR_PIN = 6;
const int8_t SYNC_PIN = 7;
#elif defined(__AVR_ATmega2560__)
const int8_t SIGNAL_PIN = 4;  // PG5
const int8_t ENABLE_PIN = 5;  // PE3
const int8_t MONITOR_PIN = 6; // PH3
const int8_t SYNC_PIN = 7;    // PH4
#elif defined(__AVR_ATtiny1624__) || defined(__AVR_ATtiny3224__) || \
    defined(__AVR_ATtiny1626__) || defined(__AVR_ATtiny3226__) ||   \
    defined(__AVR_ATtiny1627__) || defined(__AVR_ATtiny3227__)
// Serial Rx is at Pin_PB3 = Pin6 on 14-package
// Serial Tx is at Pin_PB2 = Pin7 on 14-package
// SDA is at Pin_PB1 = Pin8 on 14-package
// SCL is at Pin_PB0 = Pin9 on 14-package
const int8_t SIGNAL_PIN = PIN_PA1;  // Pin11 on 14-package
const int8_t ENABLE_PIN = PIN_PA2;  // Pin12 on 14-package
const int8_t MONITOR_PIN = PIN_PA3; // Pin13 on 14-package
const int8_t SYNC_PIN = PIN_PA4;    // Pin2 on 14-package
#elif defined(ARDUINO_ARCH_ESP32)
const int8_t SIGNAL_PIN = 14;  // = GPIO14
const int8_t ENABLE_PIN = 25;  // = GPIO25
const int8_t MONITOR_PIN = 26; // = GPIO26
const int8_t SYNC_PIN = 27;    // = GPIO27
// SDA is at GPIO21
// SCL is at GPIO22
#else
#error "Board not supported"
#endif

void formatTimeElements(const tmElements_t &tm, char *buffer, uint8_t bufferLength, const char *prefix = "")
{
    snprintf(
        buffer,
        bufferLength,
        "%s%04d-%02d-%02d %02d:%02d:%02d",
        prefix,
        tmYearToCalendar(tm.Year), // Converts offset from 1970 to full year (e.g., 2026)
        tm.Month,
        tm.Day,
        tm.Hour,
        tm.Minute,
        tm.Second);
}

