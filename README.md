# MsfListener

The **MsfListener** library listens for data from a demodulated MSF time signal and decodes it after removing noise. Features include:

- An effective adaptive noise filter to improve success rate
- Synchronous or Asynchronous mode
- Additional I/O options as follows:
  - **Enable** - Allow the library to enable and disable the MSF receiver module as needed
  - **Monitor** - Allow the filtered pulses to be output to a pin
  - **Sync** - For maximum accuracy send out a sync pulse at the start of the minute for which the data is valid. ( Practical experimentation reveals that decent accuracy is achieved in this way, with the sync pulse being typically triggered 12-24ms before the new minute commences )
- When the listener is actively recording valid data, this status can be observed via **getTrackingStatus()** method.
- Data is checked for parity errors
- Resulting data includes all the important time and date fields (_Note that DUT data is ignored_). Multiple format options are supported, including **tm** and **Unix epoch timestamp**

Author: Tony Brophy

## Tests

The library has been tested on the Arduino platform for the following microcontrollers:

- **Uno, Nano**
- **ATtiny1624**
- **ESP32 Devkit V1**

Other AVR boards such as the Mega are expected to work

## Dependencies

- paulstoffregen/Time @ ^1.6.1

## Usage

To get the latest decoded time signal data from Anthorn,
the **grab()** method is called on the **MsfListener** object.
Basic usage is shown below for the synchronous and asynchronous modes of operation.

```cpp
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
  bool success = msfListener.grab(1, true);
  if (success) {
    timeSignalData = msfListener.getData();
  }
  delay(1000);
}

```

The asychronous option allows the microcontroller to perform other tasks while the latest time data is being sought.

```cpp
#include <avr/io.h>
#include <MsfListener.h>

MsfListener msfListener(PD2);
MsfData timeSignalData;

void setup() {
  /* The MSF module can be automatically enabled/disabled from a designated pin */
  msfListener.setEnablePin(PD6);
}

void loop() {

  // Non blocking version of grab()
  msfListener.grab();

  // Perform other tasks ...

  // Periodically check for time data
  if (msfListener.hasJustCompleted()) {
    timeSignalData = msfListener.getData();
    if (timeSignalData.isValid){
      // Do something with valid time data
    }
  }
  delay(1000);
}

```

The examples folder includes more complete demonstrations with accompanying Serial output including interfacing with the DS3231 Real Time Clock.

---

The library source header **MsfListener.h** contains documentation which provides further insight into the available functionality.

## Utility Functions

Several date related utilities and format conversions are exposed in the **DateUtility** and **DateConversion** namespaces. 

```cpp
#include <DateUtility.h>
#include <DateConversion.h>
```

These late additions to the library were deemed necessary to avoid the many frustrations experienced when
attempting to workaround TZ and epoch inconsitencies and side-effects.
