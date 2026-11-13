/**
 * @file MsfListenerTypes.h
 * @author Tony Brophy
 * @brief Types required by MsfListener library
 *
 */
#pragma once

#include "Arduino.h"
#include <time.h>

/**
 * @brief ListeningState enum defines the States of the decoding machine when interpreting the MSF signal
 *
 */
typedef enum
{
  StateDisabled,
  StateSeeking,
  StateReading,
  StateValidating,
  StateDataReady
} ListeningState;

/**
 * @brief PulseType enum defines the range of valid MSF pulses
 *
 */
typedef enum
{
  Pulse_ERROR,
  Pulse_00,
  Pulse_10,
  Pulse_11  
} PulseType;

/**
 * @brief MsfData struct holds the decoded data and time data from an MSF data packet
 *
 */
struct MsfData
{
  bool isValid;
  uint16_t year;
  uint8_t month;
  uint8_t dayOfMonth;
  uint8_t dayOfWeek;
  uint16_t dayOfYear;
  uint8_t hour;
  uint8_t minute;
  bool isDst;
  bool isDstChangePending;
  tm timeInfo;
  time_t epochTimestamp;
};
