/**
 * @file MsfListener.cpp
 * @author Tony Brophy
 * @brief Implementation file for the MsfListener class which reads the MSF data packet
 *
 */

#include "Arduino.h"
#include "MsfListener.h"
#include "MsfDataPacket.h"

#define UNO_OR_MEGA ( \
  defined(__AVR_ATmega168P__) || defined(__AVR_ATmega328P__) || \
  defined(__AVR_ATmega2560__) \
)

#define TINY2_LARGE ( \
  defined(__AVR_ATtiny1624__) || defined(__AVR_ATtiny3224__) || \
  defined(__AVR_ATtiny1626__) || defined(__AVR_ATtiny3226__) || \
  defined(__AVR_ATtiny1627__) || defined(__AVR_ATtiny3227__)   \
)

/**************************** Harware specific setups ***********************************/

#if (UNO_OR_MEGA)

void setupAVR()
{
  cli(); // Clear global interrupts
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;
  TCCR1B |= (1 << WGM12);              // Clear Timer on Compare
  TCCR1B |= (1 << CS11) | (1 << CS10); // Prescaler = 64
  OCR1A = 249;                         // 1ms @ 16MHz: (16000000 / (64 * 1000)) - 1 = 249
  TIFR1 |= (1 << OCF1A);               // Clear pending
  TIMSK1 |= (1 << OCIE1A);             // Enable Timer 1 Interrupt
  sei();                               // Enable global interrupts
}

ISR(TIMER1_COMPA_vect)
{
  MsfListener::__tickAt1KHz();
}

#elif (TINY2_LARGE)

void setupATtiny2(){
    cli();
    TCB0.CTRLA = 0x00; // Disable
    TCB0.CTRLB = 0x00; // Set to Periodic Interrupt Mode
    TCB0.CNT = 0;
    TCB0.CCMP = 20000; // For 20MHz clock
    TCB0.INTCTRL = TCB_CAPT_bm; // Enable Capture/Interrupt
    TCB0.CTRLA = TCB_ENABLE_bm; // Enable Timer with CLK_PER (no prescaler)
    sei();
}

ISR(TCB0_INT_vect) {
  TCB0.INTFLAGS = TCB_CAPT_bm; // Clear interrupt flag
  MsfListener::__tickAt1KHz();
}

#elif defined(ARDUINO_ARCH_ESP32)

static hw_timer_t *timer = NULL;

// The ISR function must have the ARDUINO_ISR_ATTR attribute
// to ensure the code resides in the fast IRAM memory.
void ARDUINO_ISR_ATTR onTimer()
{
  MsfListener::__tickAt1KHz();
}

void setupESP32()
{

  // Alternative implementation to check  ...
  // 1. Initialize timer 0, prescaler 80 (ESP32 clock is 80MHz, so 80MHz/80 = 1,000,000 ticks/sec)
  // 2. Count up (true)
  // timer = timerBegin(0, 80, true);

  // Attach the onTimer function to our timer
  // timerAttachInterrupt(timer, &MsfListener::__tickAt1KHz(), true);

  // Set alarm to trigger every 1,000 ticks (1,000 ticks = 1 ms)
  // Repeat the alarm (true)
  // timerAlarmWrite(timer, 1000, true);

  // Start the alarm
  // timerAlarmEnable(timer);

  // Configure timer at 1 MHz base (1 tick = 1 microsecond)
  timer = timerBegin(1000000);
  timerAttachInterrupt(timer, &MsfListener::__tickAt1KHz);

  // 1000 microseconds = 1 millisecond interval (1 kHz frequency)
  timerAlarm(timer, 1000, true, 0);
}

#elif defined(CORE_TEENSY) || defined(ARDUINO_ARCH_ARM)

IntervalTimer _1KHzTimer;

void setupTeensy()
{
  // Allocate a hardware timer to trigger every 1000 microseconds (1 ms)
  _1KHzTimer.begin(MsfListener::__tickAt1KHz, 1000);
}

#endif

/****************************************************************************************/

const uint8_t LEVEL_BUFFER = 20;
const uint8_t HYSTERESIS = 20;
const uint16_t PULSE_END_JITTER = 50;    // Typical pulse end extended period by observation (ms)
const uint16_t PULSE_END_TOLERANCE = 60; // Maximum tolerated error in pulse length (ms)

const uint8_t MIN_COUNTER = 0;
const uint8_t LOW_TRIGGER = MIN_COUNTER + LEVEL_BUFFER;
const uint8_t HIGH_TRIGGER = LOW_TRIGGER + HYSTERESIS;
const uint8_t MAX_COUNTER = HIGH_TRIGGER + LEVEL_BUFFER;

const uint16_t VALIDITY_WINDOW = 30000;                       // Grabbed time is valid for this period (ms)
const uint16_t FINAL_PULSE_PERIOD = 100;                      // Pulse period of second[59] (ms) = 100 always
const uint16_t FILTER_LAG_PERIOD = LEVEL_BUFFER + HYSTERESIS; // Lag between original signal and filtered signal
// MINUTE_MARK_LEAD_PERIOD is the delay between decoding the pulse at second[59] and real time start of the next minute
const uint16_t MINUTE_MARK_LEAD_PERIOD = 1000 - (FILTER_LAG_PERIOD + FINAL_PULSE_PERIOD + PULSE_END_JITTER);
const uint8_t SYNC_PULSE_LENGTH = 10;

MsfListener *MsfListener::_instance = nullptr;

MsfListener::MsfListener(uint8_t signalPin, bool inverted)
{
  _instance = this;
  _signalPin = signalPin;
  _invertedSignal = inverted;
}

void MsfListener::setEnablePin(uint8_t enablePin, bool inverted)
{
  this->_enablePin = enablePin;
  this->_invertedEnable = inverted;
  this->_enablePinSet = true;
}

void MsfListener::setMonitorPin(uint8_t monitorPin)
{
  this->_monitorPin = monitorPin;
  this->_monitorPinSet = true;
}

void MsfListener::setSyncPin(uint8_t syncPin)
{
  this->_syncPin = syncPin;
  this->_syncPinSet = true;
}

void MsfListener::startListening()
{
  this->setupIO();
  this->setupTimeZone();

#if (UNO_OR_MEGA)
  setupAVR();
#elif (TINY2_LARGE)
  setupATtiny2();
#elif defined(ARDUINO_ARCH_ESP32)
  setupESP32();
#elif defined(CORE_TEENSY) || defined(ARDUINO_ARCH_ARM)
  setupTeensy();
#else
#error "Not supported on this platform"
#endif
}

void MsfListener::stopListening()
{
  if (this->_currentState == StateDisabled)
  {
    return; // Already stopped
  }

#if (UNO_OR_MEGA)
  TIMSK1 &= ~(1 << OCIE1A); // Disable Timer 1 Interrupt
#elif (TINY2_LARGE)
  TCB0.CTRLA = 0x00;
#elif defined(ARDUINO_ARCH_ESP32)
  // TODO: TEST THIS ON ESP32
  // TODO: stop the timer and detach the interrupt
  timerDetachInterrupt(timer);
#elif defined(CORE_TEENSY) || defined(ARDUINO_ARCH_ARM)
  // TODO: TEST THIS ON TEENSY
  // TODO: stop the timer and detach the interrupt
  _1KHzTimer.end();
#else
#error "Not supported on this platform"
#endif

  // Deactivate enable
  if (this->_enablePinSet)
  {
    if (this->_invertedEnable)
      digitalWrite(this->_enablePin, 1);
    else
      digitalWrite(this->_enablePin, 0);
  }

  this->_currentState = StateDisabled;
}

bool MsfListener::getCleanedSignal()
{
  return this->_filteredSignal;
}

bool MsfListener::getTrackingStatus()
{
  return this->_packetSynced;
}

bool MsfListener::grab(uint8_t maxAttempts, SuccessCallback successCallback)
{
  this->_maxAttempts = maxAttempts;
  this->_successCallback = successCallback;
  this->_attemptNumber = 1;
  bool isAsyncMode = this->_successCallback != nullptr;

  if (this->_currentState == StateDataReady)
  {
    if (isAsyncMode)
    {
      this->_successCallback(true);
    }
    return true;
  }

  this->_currentState = StateSeeking;
  this->_packetSynced = false;

  this->startListening();

  // Don't block when using a callback
  if (isAsyncMode)
  {
    return false;
  }

  // If synchronous, wait for the result
  while (this->_currentState != StateDataReady && this->_currentState != StateDisabled)
  {
    delay(10);
  }
  return this->_currentState == StateDataReady;
}

MsfData MsfListener::getData()
{
  MsfData data;
  data.isValid = this->_currentState == StateDataReady;
  data.year = this->_msfDataPacket.getYear();
  data.month = this->_msfDataPacket.getMonth();
  data.dayOfMonth = this->_msfDataPacket.getDay();
  data.dayOfWeek = this->_msfDataPacket.getDayOfWeek();
  data.dayOfYear = this->_msfDataPacket.getDayOfYear();
  data.hour = this->_msfDataPacket.getHour();
  data.minute = this->_msfDataPacket.getMinute();
  data.isDst = this->_msfDataPacket.getDaylightSavingTimeFlag();
  data.isDstChangePending = this->_msfDataPacket.getDaylightSavingTimeChangePending();
  data.timeInfo = this->_msfDataPacket.getTimeInfo();
  data.epochTimestamp = this->_msfDataPacket.getEpochTimestamp();
  return data;
}

tm MsfListener::getTimeInfo()
{
  return this->getData().timeInfo;
}

time_t MsfListener::getEpochTimestamp()
{
  return this->getData().epochTimestamp;
}

uint16_t MsfListener::getAttemptNumber()
{
  return this->_attemptNumber;
}

void MsfListener::__tickAt1KHz()
{
  if (_instance != nullptr)
  {
    _instance->takeSample();
  }
}

void MsfListener::takeSample()
{
  bool isMinuteMarker;
  uint8_t pulseType;
  uint8_t previousfilteredSignal = this->_filteredSignal;
  uint8_t rawSignal = digitalRead(this->_signalPin);

  // Invert signal as required
  rawSignal = rawSignal ^ this->_invertedSignal;

  int8_t confidence = (this->_weightedSignal == rawSignal) ? 2 : 1;
  int8_t bias = rawSignal ? confidence : -confidence;
  this->_weightedSignal += bias;
  if (this->_weightedSignal > MAX_COUNTER)
    this->_weightedSignal = MAX_COUNTER;
  if (this->_weightedSignal < MIN_COUNTER)
    this->_weightedSignal = MIN_COUNTER;

  if (!this->_filteredSignal && (this->_weightedSignal >= HIGH_TRIGGER))
    this->_filteredSignal = 1;
  if (this->_filteredSignal && (this->_weightedSignal <= LOW_TRIGGER))
    this->_filteredSignal = 0;

  // Send state to monitor pin
  if (this->_monitorPinSet)
  {
    if (this->_filteredSignal)
      digitalWrite(this->_monitorPin, 1);
    else
      digitalWrite(this->_monitorPin, 0);
  }

  switch (this->_currentState)
  {
  case StateSeeking:
    // Look for a Rising Edge
    if (previousfilteredSignal == 0 && this->_filteredSignal == 1)
    {
      this->_pulseDuration = 0;
      this->_currentState = StateReading;
    }
    break;

  case StateReading:
    this->_pulseDuration++; // Increment duration every 1ms

    // Look for a Falling Edge
    if (previousfilteredSignal == 1 && this->_filteredSignal == 0)
    {
      this->_currentState = StateValidating;
    }
    break;

  case StateValidating:
    isMinuteMarker = this->_pulseDuration >= 500;

    if (!this->_packetSynced)
    {
      if (isMinuteMarker)
      {
        this->_packetSynced = true;
        this->_secondIndex = 0;
        this->_packetErrorDetected = false;
      }
      this->_currentState = StateSeeking;
      return;
    }

    // Already synced to minute marker ...

    // First data point will be at position 1
    this->_secondIndex++;
    if (this->_secondIndex > 59)
      this->_secondIndex = 0; // Overflow safety

    this->_bit_A_buffer[this->_secondIndex] = false;
    this->_bit_B_buffer[this->_secondIndex] = false;
    pulseType = 0;
    if (this->_pulseDuration >= 100 && this->_pulseDuration <= (100 + PULSE_END_TOLERANCE))
      pulseType = 1;
    if (this->_pulseDuration >= 200 && this->_pulseDuration <= (200 + PULSE_END_TOLERANCE))
      pulseType = 2;
    if (this->_pulseDuration >= 300 && this->_pulseDuration <= (300 + PULSE_END_TOLERANCE))
      pulseType = 3;
    switch (pulseType)
    {
    case 3:
      this->_bit_B_buffer[this->_secondIndex] = true;
      [[fallthrough]];
    case 2:
      this->_bit_A_buffer[this->_secondIndex] = true;
      [[fallthrough]];
    case 1:
      this->_currentState = StateSeeking;
      break;
    default:
      this->_packetErrorDetected = true;
      break;
    }
    this->_packetReady = !this->_packetErrorDetected && (this->_secondIndex == 59);

    if (this->_packetReady)
    {
      this->_msfDataPacket.setData(this->_bit_A_buffer, this->_bit_B_buffer);
      this->_packetErrorDetected = !this->_msfDataPacket.parityCheck();
    }

    if (this->_packetErrorDetected)
    {
      this->_packetSynced = false;
      this->_currentState = StateSeeking;
      bool isLastAttempt = (this->_maxAttempts != 0) &&
                           (this->_attemptNumber == this->_maxAttempts);
      if (isLastAttempt)
      {
        this->stopListening();
        if (this->_successCallback != nullptr)
        {
          this->_successCallback(false);
        }
      }
      else
      {
        this->_attemptNumber = this->_attemptNumber + 1;
      }
      break;
    }

    if (this->_packetReady)
    {
      this->_validityCountdown = VALIDITY_WINDOW;
      this->_currentState = StateDataReady;
      if (this->_successCallback != nullptr)
      {
        this->_successCallback(true);
      }
    }
    break;
  case StateDataReady:
  {
    this->_validityCountdown--;
    const int16_t syncTimeStart = VALIDITY_WINDOW - MINUTE_MARK_LEAD_PERIOD;
    const int16_t syncTimeEnd = VALIDITY_WINDOW - MINUTE_MARK_LEAD_PERIOD - SYNC_PULSE_LENGTH;
    if (this->_syncPinSet)
    {
      if (this->_validityCountdown == syncTimeStart)
        digitalWrite(this->_syncPin, 0);
      if (this->_validityCountdown == syncTimeEnd)
        digitalWrite(this->_syncPin, 1);
    }
    if (!this->_validityCountdown)
    {
      this->stopListening();
    }
    break;
  }
  case StateDisabled:
    break;
  default:
    break;
  }
}

void MsfListener::setupIO()
{
  pinMode(this->_signalPin, INPUT);

  // Set enable as output and make active
  if (this->_enablePinSet)
  {
    pinMode(this->_enablePin, OUTPUT);
    if (this->_invertedEnable)
      digitalWrite(this->_enablePin, 0);
    else
      digitalWrite(this->_enablePin, 1);
  }

  // Set monitor as output
  if (this->_monitorPinSet)
  {
    pinMode(this->_monitorPin, OUTPUT);
  }

  // Set sync as output
  if (this->_syncPinSet)
  {
    pinMode(this->_syncPin, OUTPUT);
    digitalWrite(this->_syncPin, 1);
  }
}

void MsfListener::setupTimeZone()
{
#if (UNO_OR_MEGA)
  set_zone(0);
  set_dst(NULL);
#elif (TINY2_LARGE)
  set_zone(0);
  set_dst(NULL);
#elif defined(ARDUINO_ARCH_ESP32)
  setenv("TZ", "UTC0", 1);
  tzset();
#elif defined(TEENSY_CORE) || defined(ARDUINO_ARCH_ARM)
  // Default is UTC
#endif
}