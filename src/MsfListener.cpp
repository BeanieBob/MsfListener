/**
 * @file MsfListener.cpp
 * @author Tony Brophy
 * @brief Implementation file for the MsfListener class which reads the MSF data packet
 *
 */

#include "MsfListener.h"
#include "MsfListenerHal.h"
#include "DateUtility.h"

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
const uint8_t SYNC_PULSE_LENGTH = 1;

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
  MsfListenerHal::startHardwareTimer(__tickAt1KHz);
}

void ISR_ATTR MsfListener::writeToBuffer(uint8_t buffer[], uint8_t bitIndex, bool value)
{
  if (value)
    buffer[bitIndex / 8] |= (1 << (bitIndex % 8));
  else
    buffer[bitIndex / 8] &= ~(1 << (bitIndex % 8));
}

void ISR_ATTR MsfListener::stopListening()
{
  if (this->_currentState == StateDisabled)
  {
    return; // Already stopped
  }
  MsfListenerHal::stopHardwareTimer();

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

bool MsfListener::grab(uint8_t maxAttempts, bool synchronous)
{
  this->_hasJustCompleted = false;
  this->_maxAttempts = maxAttempts;
  this->_attemptNumber = 1;

  if (this->_currentState == StateDataReady)
  {
    if (!synchronous)
    {
      this->_hasJustCompleted = true;
    }
    return true;
  }

  this->_currentState = StateSeeking;
  this->_packetSynced = false;
  this->_dataCached = false;

  this->startListening();

  // Don't block when asynchronous
  if (!synchronous)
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

bool MsfListener::hasJustCompleted()
{
  const bool result = this->_hasJustCompleted;
  this->_hasJustCompleted = false;
  return result;
}

MsfData MsfListener::getData()
{
  this->_data.isValid = this->_currentState == StateDataReady;
  this->_data.isDst = this->_msfDataPacket.getDaylightSavingTimeFlag();
  this->_data.isDstChangePending = this->_msfDataPacket.getDaylightSavingTimeChangePending();
  this->_data.year = this->_msfDataPacket.getYear();
  this->_data.month = this->_msfDataPacket.getMonth();
  this->_data.dayOfMonth = this->_msfDataPacket.getDay();
  this->_data.dayOfWeek = this->_msfDataPacket.getDayOfWeek();
  this->_data.hour = this->_msfDataPacket.getHour();
  this->_data.minute = this->_msfDataPacket.getMinute();
  this->_dataCached = true;
  return this->_data;
}

tm MsfListener::getTimeInfo()
{
  if (!this->_dataCached)
    this->getData();

  tm timeinfo;
  timeinfo.tm_year = this->_data.year - 1900; // Years since 1900
  timeinfo.tm_mon = this->_data.month - 1;    //  Months since January (0-11)
  timeinfo.tm_mday = this->_data.dayOfMonth;
  timeinfo.tm_hour = this->_data.hour;
  timeinfo.tm_min = this->_data.minute;
  timeinfo.tm_sec = 0;
  timeinfo.tm_wday = this->_data.dayOfWeek;
  timeinfo.tm_isdst = this->_data.isDst ? 1 : 0;
  timeinfo.tm_yday = DateUtility::dayOfTheYear(this->_data.year, this->_data.month, this->_data.dayOfMonth);
  return timeinfo;
}

tmElements_t MsfListener::getTmElements()
{
  if (!this->_dataCached)
    this->getData();

  tmElements_t tmElements;
  tmElements.Year = this->_data.year - 1970;
  tmElements.Month = this->_data.month;
  tmElements.Day = this->_data.dayOfMonth;
  tmElements.Hour = this->_data.hour;
  tmElements.Minute = this->_data.minute;
  tmElements.Second = 0;
  tmElements.Wday = this->_data.dayOfWeek + 1; // 1 = Sunday
  return tmElements;
}

time_t MsfListener::getEpochTimestamp()
{
  tmElements_t tmElements = this->getTmElements();
  time_t epochValue = makeTime(tmElements);
  if (this->_data.isDst)
    epochValue -= SECS_PER_HOUR;
  return epochValue;
}

uint16_t MsfListener::getAttemptNumber()
{
  return this->_attemptNumber;
}

uint16_t MsfListener::getPacketErrorCode(){
  return this->_packetErrorCode;
}

void MsfListener::__testStub(uint8_t a[], bool isDst){
  this->_dataCached = false;
  this->_bit_B_buffer[7] = isDst ? 0x04 : 0x00;
  this->_msfDataPacket.setData(a, this->_bit_B_buffer);
  this->_attemptNumber = 1;
  this->_packetErrorDetected = false;
  this->_packetErrorCode = this->_msfDataPacket.parityCheck() ? 0 : 1;
  this->_currentState = StateDataReady;
  this->_hasJustCompleted = true;
};

void ISR_ATTR MsfListener::__tickAt1KHz()
{
  if (_instance != nullptr)
  {
    _instance->takeSample();
  }
}

void ISR_ATTR MsfListener::takeSample()
{
  bool isMinuteMarker;
  PulseType pulseType;
  bool previousfilteredSignal = this->_filteredSignal;
  bool rawSignal = digitalRead(this->_signalPin);

  // Invert signal as required
  rawSignal = rawSignal ^ this->_invertedSignal;

  int8_t confidence = (this->_filteredSignal == rawSignal) ? 2 : 1;
  int8_t bias = rawSignal ? confidence : -confidence;
  this->_weightedSignal += bias;
  if (this->_weightedSignal > MAX_COUNTER)
    this->_weightedSignal = MAX_COUNTER;
  if (this->_weightedSignal < MIN_COUNTER)
    this->_weightedSignal = MIN_COUNTER;

  if (!this->_filteredSignal && (this->_weightedSignal >= HIGH_TRIGGER))
    this->_filteredSignal = true;
  if (this->_filteredSignal && (this->_weightedSignal <= LOW_TRIGGER))
    this->_filteredSignal = false;

  // Send state to monitor pin
  if (this->_monitorPinSet)
  {
    digitalWrite(this->_monitorPin, this->_filteredSignal);
  }

  switch (this->_currentState)
  {
  case StateSeeking:
    // Look for a Rising Edge
    if (!previousfilteredSignal && this->_filteredSignal)
    {
      this->_pulseDuration = 0;
      this->_currentState = StateReading;
    }
    break;

  case StateReading:
    this->_pulseDuration++; // Increment duration every 1ms

    // Ignore DUT1 codes which can cause decoding issues when AB = 01.
    if (this->_secondsIndex < 17)
    {
      // Wait until DUT1 code has passed
      if (this->_pulseDuration > 500)
      {
        this->_secondsIndex++;
        this->_currentState = StateSeeking;
      }
    }
    else
    {
      // Look for a Falling Edge
      if (previousfilteredSignal && !this->_filteredSignal)
      {
        this->_currentState = StateValidating;
      }
    }
    break;

  case StateValidating:
    isMinuteMarker = this->_pulseDuration >= 500;

    if (!this->_packetSynced)
    {
      if (isMinuteMarker)
      {
        this->_packetSynced = true;
        this->_secondsIndex = 0;
        this->_packetErrorDetected = false;
        this->_packetErrorCode = 0;
      }
      this->_currentState = StateSeeking;
      return;
    }

    // Already synced to minute marker ...

    // First data point will be at position 1
    this->_secondsIndex++;
    if (this->_secondsIndex > 59)
      this->_secondsIndex = 0; // Overflow safety

    pulseType = Pulse_ERROR;
    if (this->_pulseDuration >= 100 && this->_pulseDuration <= (100 + PULSE_END_TOLERANCE))
      pulseType = Pulse_00;
    if (this->_pulseDuration >= 200 && this->_pulseDuration <= (200 + PULSE_END_TOLERANCE))
      pulseType = Pulse_10;
    if (this->_pulseDuration >= 300 && this->_pulseDuration <= (300 + PULSE_END_TOLERANCE))
      pulseType = Pulse_11;

    this->writeToBuffer(this->_bit_A_buffer, this->_secondsIndex, false);
    this->writeToBuffer(this->_bit_B_buffer, this->_secondsIndex, false);
    switch (pulseType)
    {
    case Pulse_11:
      this->writeToBuffer(this->_bit_B_buffer, this->_secondsIndex, true);
      [[fallthrough]];
    case Pulse_10:
      this->writeToBuffer(this->_bit_A_buffer, this->_secondsIndex, true);
      [[fallthrough]];
    case Pulse_00:
      this->_currentState = StateSeeking;
      break;
    default:
      this->_packetErrorDetected = true;
      break;
    }
    this->_packetReady = !this->_packetErrorDetected && (this->_secondsIndex == 59);

    if (this->_packetReady)
    {
      this->_msfDataPacket.setData(this->_bit_A_buffer, this->_bit_B_buffer);
      this->_packetErrorDetected = !this->_msfDataPacket.parityCheck();
      this->_packetErrorCode = this->_packetErrorDetected ? 1 : 0;
    }

    if (this->_packetErrorDetected)
    {
      this->_packetErrorCode = (this->_secondsIndex * 1000) + this->_pulseDuration;
      this->_packetSynced = false;
      this->_currentState = StateSeeking;
      bool isLastAttempt = (this->_maxAttempts != 0) &&
                           (this->_attemptNumber == this->_maxAttempts);
      if (isLastAttempt)
      {
        this->stopListening();
        this->_hasJustCompleted = true;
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
      this->_hasJustCompleted = true;
    }
    break;
  case StateDataReady:
  {
    this->_validityCountdown--;
    const int16_t syncTimeStart = VALIDITY_WINDOW - MINUTE_MARK_LEAD_PERIOD;
    if (this->_syncPinSet)
    {
      digitalWrite(this->_syncPin, 1);
      if (this->_validityCountdown == syncTimeStart)
        digitalWrite(this->_syncPin, 0);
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