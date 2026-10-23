# MsfListener

The **MsfListener** library listens for data from a  demodulated MSF time signal and decodes it after removing noise. Features include:
  - An effective adaptive noise filter to improve success rate
  - Synchronous or Asynchronous behaviour
  - Additional I/O options as follows: 
    - Enable - Allow the library to enable and disable the MSF receiver module as needed
    - Monitor - Allow the filtered pulses to be output to a pin
    - Sync - For maximum accuracy send out a sync pulse at the start of the minute for which the data is valid. ( Practical experimentation reveals that decent accuracy is achieved in this way, with the sync pulse being typically triggered 12-24ms before the new minute commences )
  - When the listener is actively recording valid data, this status can be observed via **getTrackingStatus()** method. 
  - Data is checked for parity errors
  - Resulting data includes all the important fields and 
  provides multiple format options including **tm** and **Unix epoch timestamp** 


Author: Tony Brophy

## Tests

The library has been tested on the Arduino platform for the following microcontrollers:
- Uno
- Nano
- ESP32
- Teensy

Other AVR boards such as the Mega are expected to work

## Dependencies
- No dependencies

## Usage

To get the latest decoded time signal data from Anthorn,
the **grab()** method is called on the **MsfListener** object.
Basic usage is shown below for the synchronous and asynchronous modes of operation.  

```Arduino
#include <avr/io.h>
#include <MsfListener.h>

MsfListener msfListener(PD2);
MsfData timeSignalData;

void setup() {
  /* The MSF module can be automatically enabled/disabled from a designated pin */
  msfListener.setEnablePin(PD6);
}

void loop() {
  // This is the blocking version of grab()
  bool success = msfListener.grab();
  if (success) {
    timeSignalData = msfListener.getData();
  }
  delay(1000);
}

```
The asychronous option allows the microcontroller to perform other tasks while the latest time data is being sought.
```Arduino
#include <avr/io.h>
#include <MsfListener.h>

MsfListener msfListener(PD2);
MsfData timeSignalData;
bool grabInProgress = false;
bool grabSuccess = false;

void grabCompleted(bool success) {  
  grabInProgress = false;
  grabSuccess = success;
}

void setup() {
  /* The MSF module can be automatically enabled/disabled from a designated pin */
  msfListener.setEnablePin(PD6);
}

void loop() {
  grabInProgress = true;

  // Non blocking version of grab()
  msfListener.grab(1, grabCompleted);

  while(grabInProgress) {
    //Perform other tasks
  }

  if (grabSuccess) {
    timeSignalData = msfListener.getData();
  }
  delay(1000);
}

```
The examples folder includes more complete demonstrations with Serial output. One of the
examples includes time correction for the DS3231 Real Time Clock.

---

The library source header **MsfListener.h** contains documentation which provides further insight into the available functionality.  