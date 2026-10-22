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
 * @brief SuccessCallback is a delegate for a function that takes a bool parameter and returns void.
 * 
 */
typedef void (*SuccessCallback)(bool success);

/**
 * @brief ListeningState enum defines the States of the decoding machine when interpreting the MSF signal
 * 
 */
typedef enum {
    StateDisabled,
    StateSeeking,
    StateReading,
    StateValidating,
    StateDataReady
} ListeningState;

/**
 * @brief MsfData struct holds the decoded data and time data from an MSF data packet
 *  
 */
struct MsfData {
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
