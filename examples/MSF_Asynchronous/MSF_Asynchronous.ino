/*
    MSF_Asynchronous

    Purpose:
      Demonstrates the operation of the MSF Listener library by directly displaying
      the results of decoded data packet readings via the Serial Monitor.
        This sketch uses the non-blocking Asynchronous method. This allows us to
      query the status of the data acquisition while it is in progress as well as
      performing other tasks if required.

    Wiring Connections as follows:
      * Provide appropriate power to the MSF receiver module and ensure that there
        is a shared ground with the microcontroller board.
      * Connect the signal output from the MSF receiver to a chosen IO pin on the
        microcontroller and edit the designation for SIGNAL_PIN in the sketch if
        necessary.
      * Ensure that the enable pin on the MSF receiver is activated. Alternatively
        connect the receiver's enable pin to a microcontoller IO pin, and use the
        setEnablePin() to grant control to the software

    WARNING: Logic level adjustments may be required between microcontroller and
    receiver modules to avoid permanent damage.


    Instructions:
      * Open Serial Monitor
      * Upload the sketch
      * Every twenty seconds an attempt will be made to get the latest time
        signal data from the connected receiver
      * Data acquisition can take up to two minutes
      * In the meantime the progress is illustrated via the Serial Monitor
        by showing timing dots ( ... ) until the minute marker is detected,
        and then showing chevrons ( >>> ) while the data is being collated.
      * Valid data will be displayed in the Serial Monitor.
      * Acquired time signal data is considered valid for thirty seconds, so
        two consecutive data results can originate from the same packet


    2026-10-18  Tony Brophy

*/

#include <MsfListener.h>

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

const char *const WEEKDAYS[] = {
    "   Sunday",
    "   Monday",
    "  Tuesday",
    "Wednesday",
    " Thursday",
    "   Friday",
    " Saturday"};

void displayMsfData(MsfData msfData)
{
  char datestring[40];
  snprintf(datestring, sizeof(datestring),
           "%16s, %02u/%02u/%04u %02u:%02u:%02u",
           WEEKDAYS[msfData.dayOfWeek],
           msfData.dayOfMonth, msfData.month, msfData.year,
           msfData.hour, msfData.minute, 0);
  Serial.println();
  Serial.println();
  Serial.println("DATA: ");
  Serial.println();
  Serial.print("  Date & Time: ");
  Serial.println(datestring);
  Serial.print("  Daylight Savings?:     ");
  Serial.println(msfData.isDst ? "Y" : "N");
}

// *** IMPORTANT ***
// Make sure the SIGNAL_PIN value matches your setup, and that the
// second parameter is true  only if the time signal is inverted 
MsfListener msfListener(SIGNAL_PIN, true);
const uint8_t maxAttempts = 3;
bool previousTrackingStatus = false;
bool trackingStatus = false;
bool previousSignalLevel = false;
bool signalLevel = true;

void setup()
{
  Serial.begin(115200);
  msfListener.setEnablePin(ENABLE_PIN); /* The MSF module can be enabled/disabled from a designated pin */
  // msfListener.setMonitorPin(MONITOR_PIN); /* The filtered input signal can be observed at a designated pin */
  // msfListener.setSyncPin(SYNC_PIN); /* A minute marker pulse can be ouput to a designated pin whenever data has been validated */
  delay(3000); /* Allow time for Serial Monitor to open */
}

void loop()
{
  Serial.println();
  Serial.print("--- MSF Listener -- Starting grab, max attempts = ");
  Serial.print(maxAttempts);
  Serial.println(" -- May take a few minutes -- ");
  Serial.println();

  // If a grab was successful up to 30 seconds ago, this will be returned
  // otherwise a new data packet will be read from the MSF source
  msfListener.grab(maxAttempts);

  while (true)
  {
    if (msfListener.hasJustCompleted())
    {
      MsfData data = msfListener.getData();
      if (data.isValid)
      {
        displayMsfData(data);
      }
      else
      {
        Serial.println("MSF Grab failed.");
      }
      uint8_t attemptNumber = msfListener.getAttemptNumber();
      Serial.println();
      Serial.print("Attempts: ");
      Serial.println(attemptNumber);
      Serial.println();
      Serial.println();
      Serial.println("--------------------------------------------------");
      Serial.println();
      break;
    }
    
    // Visually display progress of time data grab
    previousTrackingStatus = trackingStatus;
    trackingStatus = msfListener.getTrackingStatus();
    previousSignalLevel = signalLevel;
    signalLevel = msfListener.getCleanedSignal();
    if (previousTrackingStatus != trackingStatus)
      Serial.println(); // Tracking status change

    // To periodically record progress, only print a character on low edge of signal
    // Print "..." until a minute-sync is found, then print ">>>"
    if (signalLevel || (previousSignalLevel == signalLevel))
      continue;
    char progressChar = trackingStatus ? '>' : '.';
    Serial.print(progressChar);

    delay(100);
  }
  delay(20UL * 1000); // Grab again 20 seconds later
}
