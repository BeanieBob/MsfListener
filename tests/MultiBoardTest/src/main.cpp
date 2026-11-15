#include <Arduino.h>
#include <MsfListener.h>
#include <RTClib.h>

#if defined(__AVR_ATmega168P__) || defined(__AVR_ATmega328P__)
const int8_t SIGNAL_PIN = PD2;
const int8_t ENABLE_PIN = PD5;
const int8_t MONITOR_PIN = PD6;
const int8_t SYNC_PIN = PD7;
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

MsfListener msfListener(SIGNAL_PIN, true);
RTC_DS3231 rtc;

bool rtcDetected = false;

const char *const WEEKDAYS[] = {
    "   Sunday",
    "   Monday",
    "  Tuesday",
    "Wednesday",
    " Thursday",
    "   Friday",
    " Saturday"};

void displayDateTime(tm timeInfo)
{
  char datestring[50];
  snprintf(datestring, sizeof(datestring),
           "%16s, %02u/%02u/%04u %02u:%02u:%02u",
           WEEKDAYS[timeInfo.tm_wday],
           timeInfo.tm_mday, timeInfo.tm_mon + 1, timeInfo.tm_year + 1900,
           timeInfo.tm_hour, timeInfo.tm_min, timeInfo.tm_sec);
  Serial.println();
  Serial.print("  Date & Time: ");
  Serial.println(datestring);
  Serial.print("  Daylight Savings?:     ");
  Serial.println(timeInfo.tm_isdst ? "Y" : "N");
}

void setup()
{
  Serial.begin(115200);
  rtcDetected = rtc.begin();
  msfListener.setEnablePin(ENABLE_PIN);
  msfListener.setMonitorPin(MONITOR_PIN);
  msfListener.setSyncPin(SYNC_PIN);
  delay(3000); /* Allow time for Serial Monitor to open */
  if (!rtcDetected)
  {
    Serial.println(F("External RTC not detected"));
    delay(3000);
  }
}

uint8_t msfAlert = 0;

void loop()
{
  // Print RTC Time every second
  if (rtcDetected) // External RTC
  {
    Serial.print("External RTC: ");
    // For ESP32 rtc.now() will store UTC, other boards will store local time
    time_t epochTime = rtc.now().unixtime();
    // For ESP32, use tz settings to convert to local time. No effect on other boards
    struct tm *timeinfo = localtime(&epochTime);
    displayDateTime(*timeinfo);
    Serial.println();
  }
#if defined(ARDUINO_ARCH_ESP32) // Internal RTC
  else
  {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo))
    {
      Serial.print("ESP32 RTC: ");
      displayDateTime(timeinfo);
      Serial.println();
    }
  }
#endif

  // Try to get MSF data every 3 minutes
  if (msfAlert == 0)
  {
    Serial.println();
    Serial.println(F("-- Attempting to grab MSF Data -- May take a few minutes -- "));
    Serial.println();
    msfListener.grab();
  }

  if (msfListener.hasJustCompleted())
  {
    MsfData data = msfListener.getData();
    bool grabSuccess = data.isValid;
    Serial.println();
    Serial.println(F("-- MSF Data Grab Completed --"));
    Serial.println();
    if (grabSuccess)
    {
      Serial.println(F("-- Successfully obtained MSF time data."));
      Serial.print("MSF: ");
      displayDateTime(data.timeInfo);
      Serial.println();
      if (rtcDetected)
      {
        Serial.println("-- Adjusting External RTC ...");
        Serial.println();
        time_t epochTimestamp = data.epochTimestamp;
#ifndef ARDUINO_ARCH_ESP32
        epochTimestamp = epochTimestamp + (data.isDst ? 3600 : 0);
#endif
        rtc.adjust(DateTime(epochTimestamp));
      }
#if defined(ARDUINO_ARCH_ESP32)
      else
      {
        Serial.println("-- Adjusting Internal RTC ...");
        Serial.println();
        struct timeval timeValue;
        timeValue.tv_sec = data.epochTimestamp;
        timeValue.tv_usec = 0;
        settimeofday(&timeValue, nullptr);
      }
#endif
    }
    else
    {
      Serial.println(F("-- Failed to obtain MSF time data."));
    }
  }

  msfAlert += 1;
  msfAlert %= 180;
  delay(1000);
}
