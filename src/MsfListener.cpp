/**
 * @file MsfListener.cpp
 * @author Tony Brophy
 * @brief Implementation file for the MsfListener class which reads the MSF data packet
 *
 */

#include "Arduino.h"
#include "MsfListener.h"
#include "MsfDataPacket.h"
#include "MsfListener_Hal.h"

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
  configureTimeZone();
  startHardwareTimer(__tickAt1KHz);
}

void ISR_ATTR MsfListener::writeToBuffer(uint8_t buffer[], uint8_t bitIndex, bool value) {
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
  stopHardwareTimer();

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
    } else {
      // Look for a Falling Edge
      if (previousfilteredSignal && !this->_filteredSignal){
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