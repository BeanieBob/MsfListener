/*
    MSF_Set_RTC

    Purpose:
      Demonstrates the ability of the MSF Listener library to keep the time on an
      RTC module accurate. For demonstration purposes, the time signal data is
      requested far more regularly than necessary in paractice.

    Wiring Connections as follows:
      * Provide appropriate power to the MSF receiver module and ensure that there
        is a shared ground with the microcontroller board.
      * Provide appropriate power to the RTC module and ensure that there
        is a shared ground with the microcontroller board.
      * Connect the signal output from the MSF receiver to a chosen IO pin on the
        microcontroller and edit the designation for SIGNAL_PIN in the sketch if
        necessary.
      * Ensure that the enable pin on the MSF receiver is activated. Alternatively
        connect the receiver's enable pin to a microcontoller IO pin, and use the
        setEnablePin() to grant control to the software
      * Make data connections between the microcontroller and the RTC
        SDA and SCL lines.
      * If not using a DS3231, alter the example accordingly to reference the
        correct RTC module

    WARNING: Logic level adjustments may be required between microcontroller and
    receiver modules to avoid permanent damage.


    Instructions:
      * Open Serial Monitor
      * Upload the sketch
      * Every ten seconds the time will be read from the RTC and displayed
      * On first load, and after every subsequent five minutes, an attempt
        will be made to get the time from the MSF time signal
      * Data acquisition can take up to two minutes
      * The RTC time displayed will continue to be incorrect in the meantime
      * Valid data will be displayed in the Serial Monitor.
      * The RTC displayed time should now be accurately set


    2026-10-18  Tony Brophy

*/

#include <MsfListener.h>
#include "RTClib.h"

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
defined(__AVR_ATtiny1626__) || defined(__AVR_ATtiny3226__) || \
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
const int8_t SIGNAL_PIN = 2;
const int8_t ENABLE_PIN = 5;
const int8_t MONITOR_PIN = 6;
const int8_t SYNC_PIN = 7;
#else
#error "Board not supported"
#endif

const char* const WEEKDAYS[] = {
  "   Sunday",
  "   Monday",
  "  Tuesday",
  "Wednesday",
  " Thursday",
  "   Friday",
  " Saturday"
};

void displayDateTime(DateTime dt){
    char datestring[40];
    snprintf(datestring, sizeof(datestring),
      "%16s, %02u/%02u/%04u %02u:%02u:%02u",
      WEEKDAYS[dt.dayOfTheWeek()],
      dt.day(), dt.month(), dt.year(), 
      dt.hour(), dt.minute(), dt.second() );
  Serial.println(datestring);
}

MsfListener msfListener(SIGNAL_PIN, true);
RTC_DS3231 rtc;

bool rtcDetected = false;
bool dataReady = false;
bool grabSuccess = false;

void grabCompleted(bool success)
{
  dataReady = true;
  grabSuccess = success;
}

void setup()
{
  Serial.begin(115200);
  rtcDetected = rtc.begin();
  // msfListener.setMonitorPin(MONITOR_PIN); /* The filtered input signal can be observed at a designated pin */
  // msfListener.setEnablePin(ENABLE_PIN); /* The MSF module can be enabled/disabled from a designated pin */
  // msfListener.setSyncPin(SYNC_PIN); /* A minute marker pulse can be ouput to a designated pin whenever data has been validated */
  delay(3000); /* Allow time for Serial Monitor to open */
}

uint8_t msfAlert = 0;

void loop()
{
  if (!rtcDetected)
  {
    Serial.println(F("RTC not detected"));
    delay(5000);
    return;
  }

  // Print RTC Time every second
  Serial.print("RTC Date Time: ");
  displayDateTime(rtc.now());
  Serial.println();

  // Try to get MSF data every 3 minutes
  if (msfAlert == 0)
  {
    Serial.println();
    Serial.println("-- Attempting to grab MSF Data -- May take a few minutes -- ");
    Serial.println();
    msfListener.grab(1, grabCompleted);
  }

  if (dataReady)
  {
    if (grabSuccess)
    {
      MsfData data = msfListener.getData();
      Serial.println("-- Successfully obtained MSF time data.");
      uint32_t daylightAdjustedTimestamp = data.epochTimestamp;
      if (data.isDst)
        daylightAdjustedTimestamp += 3600;
      DateTime msfDateTime = DateTime(daylightAdjustedTimestamp);
      Serial.print("MSF Date Time: ");
      displayDateTime(msfDateTime);
      Serial.println("-- Adjusting RTC ...");
      rtc.adjust(msfDateTime);
    }
    else
    {
      Serial.println("-- Failed to obtain MSF time data.");
    }
    dataReady = false;
  }

  msfAlert += 1;
  if (msfAlert == 180)
    msfAlert = 0;
  delay(1000);
}
