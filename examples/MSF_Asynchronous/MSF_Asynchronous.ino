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
        by showing ... until the minute marker is detected, and then showing
        >>> while the data is being collated. 
      * Valid data will be displayed in the Serial Monitor.
      * Acquired time signal data is considered valid for thirty seconds, so
        two consecutive data results can originate from the same packet
      

    2026-10-18  Tony Brophy

*/

#include <avr/io.h>
#include <MsfListener.h>

// Set this to the pin used for the MSF signal
#define SIGNAL_PIN PD2  

const char day_0[] PROGMEM = "   Sunday";
const char day_1[] PROGMEM = "   Monday";
const char day_2[] PROGMEM = "  Tuesday";
const char day_3[] PROGMEM = "Wednesday";
const char day_4[] PROGMEM = " Thursday";
const char day_5[] PROGMEM = "   Friday";
const char day_6[] PROGMEM = " Saturday";
const char* const WEEKDAYS[] = {
  day_0, day_1, day_2, day_3, day_4, day_5, day_6
};

void displayMsfData(MsfData msfData){
    char datestring[40];
    snprintf_P(datestring, 40,
      PSTR("%16S, %02u/%02u/%04u %02u:%02u:%02u"),
      WEEKDAYS[msfData.dayOfWeek],
      msfData.dayOfMonth, msfData.month, msfData.year, 
      msfData.hour, msfData.minute, 0 );
    Serial.println(); Serial.println();
    Serial.println("DATA: "); Serial.println();
    Serial.print("  Date & Time: ");
    Serial.println(datestring);
    Serial.print("  Daylight Savings?:     ");
    Serial.println(msfData.isDst ? "Y" : "N");
}

MsfListener msfListener(SIGNAL_PIN, true);
const uint8_t maxAttempts = 3;
bool grabInProgress = false;
bool grabSuccess = false;
bool previousTrackingStatus = false;
bool trackingStatus = false;
bool previousSignalLevel = false;
bool signalLevel = true;

void grabCompleted(bool success) {  
  grabInProgress = false;
  grabSuccess = success;
}

void setup() {
  Serial.begin(115200);
  // msfListener.setMonitorPin(PD7); /* The filtered input signal can be observed at a designated pin */
  // msfListener.setEnablePin(PD6); /* The MSF module can be enabled/disabled from a designated pin */
  // msfListener.setSyncPin(PD5); /* A minute marker pulse can be ouput to a designated pin whenever data has been validated */
}

void loop() {
    Serial.println();
    Serial.print("--- MSF Listener -- Starting grab, max attempts = ");
    Serial.print(maxAttempts);Serial.println(" -- May take a few minutes -- ");
    Serial.println();

    grabInProgress = true;

    // If a grab was successful up to 30 seconds ago, this will be returned
    // otherwise a new data packet will be read from the MSF source
    msfListener.grab(maxAttempts, grabCompleted);

   // Visually display progress of time data grab  
    while(grabInProgress) {
       previousTrackingStatus = trackingStatus;
       trackingStatus = msfListener.getTrackingStatus();
       previousSignalLevel = signalLevel;
       signalLevel = msfListener.getCleanedSignal();
       if (previousTrackingStatus != trackingStatus) Serial.println(); // Tracking status change
       
       // To periodically record progress, only print a character on low edge of signal
       // Print "..." until a minute-sync is found, then print ">>>"
       if (signalLevel || (previousSignalLevel == signalLevel)) continue;
       char progressChar = trackingStatus ? '>' : '.';
       Serial.print(progressChar);
       delay(100);
    }

    if (grabSuccess) {
      displayMsfData(msfListener.getData());
    } else {
      Serial.println("MSF Grab failed.");
    }
    uint8_t attemptNumber = msfListener.getAttemptNumber();
    Serial.println();
    Serial.print("Attempts: ");
    Serial.println(attemptNumber);Serial.println();
    Serial.println();
    Serial.println("--------------------------------------------------");
    Serial.println();
    
    delay(20UL * 1000); // Grab again 20 seconds later
}
