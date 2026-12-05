/*
    MSF_Set_Esp32_RTC

    Purpose:
      Demonstrates the ability of the MSF Listener library to keep the time on the
      ESP32 internal RTC accurate. For demonstration purposes, the time signal data is
      requested far more regularly than necessary in practice.

    Wiring Connections as follows:
      * Provide appropriate power to the MSF receiver module and ensure that there
        is a shared ground with the microcontroller board.
      * Connect the signal output from the MSF receiver to a chosen IO pin on the
        microcontroller and edit the designation for SIGNAL_PIN in the sketch if
        necessary.
      * Ensure that the enable pin on the MSF receiver is activated. Alternatively
        connect the receiver's enable pin to a microcontoller IO pin, and use the
        setEnablePin() to grant control to the software.

    WARNING: Logic level adjustments may be required between microcontroller and
    receiver modules to avoid permanent damage.


    Instructions:
      * Open Serial Monitor
      * Upload the sketch
      * Every second the time will be read from the internal ESP32 RTC and displayed
      * On first load, and after every subsequent three minutes, an attempt
        will be made to get the time from the MSF time signal
      * Data acquisition can take up to two minutes
      * The internal ESP32 RTC time displayed will continue to be incorrect in the meantime
      * Acquired valid data will be displayed in the Serial Monitor.
      * The internal ESP32 RTC displayed time should now be accurately set


    2026-10-18  Tony Brophy

*/

#include <MsfListener.h>

#if defined(ARDUINO_ARCH_ESP32)
const int8_t SIGNAL_PIN = 14; // = GPIO14
const int8_t ENABLE_PIN = 25; // = GPIO25
const int8_t MONITOR_PIN = 26; // = GPIO26
const int8_t SYNC_PIN = 27; // = GPIO27
// SDA is at GPIO21
// SCL is at GPIO22
#else
#error "This example is only for ESP32."
#endif

// *** IMPORTANT ***
// Make sure the SIGNAL_PIN value matches your setup, and that the
// second parameter is true  only if the time signal is inverted 
MsfListener msfListener(SIGNAL_PIN, true);

const char* const WEEKDAYS[] = {
  "   Sunday",
  "   Monday",
  "  Tuesday",
  "Wednesday",
  " Thursday",
  "   Friday",
  " Saturday"
};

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
  msfListener.setEnablePin(ENABLE_PIN); /* The MSF module can be enabled/disabled from a designated pin */
  // msfListener.setMonitorPin(MONITOR_PIN); /* The filtered input signal can be observed at a designated pin */  
  // msfListener.setSyncPin(SYNC_PIN); /* A minute marker pulse can be ouput to a designated pin whenever data has been validated */
  delay(3000); /* Allow time for Serial Monitor to open */
}

uint8_t msfAlert = 0;

void loop()
{
  //----------------- Print RTC Time every second
  struct tm timeinfo;
  if (getLocalTime(&timeinfo))
  {
    Serial.print("ESP32 RTC: ");
    displayDateTime(timeinfo);
    Serial.println();
  }

  // ------------- Try to get MSF data every 3 minutes
  if (msfAlert == 0)
  {
    Serial.println();
    Serial.println("-- Attempting to grab MSF Data -- May take a few minutes -- ");
    Serial.println();
    msfListener.grab();
  }

  if (msfListener.hasJustCompleted())
  {
    MsfData data = msfListener.getData();
    Serial.println();
    Serial.println(F("-- MSF Data Grab Completed --"));
    Serial.println();
    if (data.isValid)
    {
      Serial.println(F("-- Successfully obtained MSF time data."));
      Serial.print("MSF: ");
      displayDateTime(data.timeInfo);
      Serial.println();
      Serial.println("-- Adjusting Internal RTC ...");
      Serial.println();
      struct timeval timeValue;
      timeValue.tv_sec = data.epochTimestamp;
      timeValue.tv_usec = 0;
      settimeofday(&timeValue, nullptr);
    }
    else
    {
      Serial.println(F("-- Failed to obtain MSF time data."));
      Serial.println();
    }
  }

  msfAlert += 1;
  msfAlert %= 180;
  delay(1000);
}
