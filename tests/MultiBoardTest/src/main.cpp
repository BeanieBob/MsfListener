#include <Arduino.h>
#include <MsfListener.h>
#include <RTClib.h>

// Set this to the pin used for the MSF signal
const int8_t SIGNAL_PIN = 2;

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
    char datestring[50];
    snprintf(datestring, sizeof(datestring),
      "%16s, %02u/%02u/%04u %02u:%02u:%02u",
      WEEKDAYS[dt.dayOfTheWeek()],
      dt.day(), dt.month(), dt.year(), 
      dt.hour(), dt.minute(), dt.second() );
  Serial.println(datestring);
}

MsfListener msfListener(SIGNAL_PIN, true);
RTC_DS3231 rtc;

bool dataReady = false;
bool grabSuccess = false;

void grabCompleted(bool success)
{
  dataReady = true;
  grabSuccess = success;
}

void setup()
{
  msfListener.setEnablePin(6); /* The MSF module can be enabled/disabled from a designated pin */
  Serial.begin(115200);
  if (!rtc.begin())
  {
    Serial.println("RTC not detected");
    while (1)
      ;
  }
}

uint8_t msfAlert = 0;

void loop()
{

  // Print RTC Time every 10 seconds
  Serial.print("RTC Date Time: ");
  displayDateTime(rtc.now());
  Serial.println();

  // Try to get MSF data every 5 minutes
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
  if (msfAlert == 30)
    msfAlert = 0;
  delay(10000);
}
