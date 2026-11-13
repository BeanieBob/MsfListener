/**
 * @file MsfDataPacket.h
 * @author Tony Brophy
 * @brief Header file for the MsfDataPacket class which manages time signal data
 *
 */
#pragma once
#include "Arduino.h"
#include <time.h>

/**
 * @brief The MsfDataPacket class provides parity checks and data extraction methods
 * for an MSF data packet
 */
class MsfDataPacket {
public:

    /**
     * @brief Populates the internal MSF data levels
     * 
     * @param a Bit A data levels for a complete minute
     * @param b Bit B data levels for a complete minute
     */
    void setData(const uint8_t a[], const uint8_t b[]);
    
    /**
     * @brief Checks the data for parity errors
     * 
     * @return True if parity checks pass, otherwise False
     */
    bool parityCheck();

    /**
     * @brief Extracts the value for Year
     * 
     * @return uint16_t 
     * @note This method returns the four digit representation
     */
    uint16_t getYear();

    /**
     * @brief Extracts the value for Month
     * 
     * @return uint8_t 
     * @note Range is 1-12
     */
    uint8_t getMonth();

    /**
     * @brief Extracts the value for Day Of Month (1-31)
     * 
     * @return uint8_t 
     */
    uint8_t getDay();

    /**
     * @brief Extracts the value for Day Of Week
     * 
     * @return uint8_t 
     * @note Range is 0-6 where 0 is Sunday
     */
    uint8_t getDayOfWeek();

    /**
     * @brief Extracts the value for Hour
     * 
     * @return uint8_t 
     * @note Civil time is returned, not UTC. Range is 0-23
     */
    uint8_t getHour();

    /**
     * @brief Extracts the value for Minute
     * 
     * @return uint8_t 
     */
    uint8_t getMinute();

    /**
     * @brief Extracts the Daylight Saving Time Flag
     * 
     * @return True if Daylight Saving is in effect, otherwise False 
     */
    bool getDaylightSavingTimeFlag();

    /**
     * @brief Extracts the Daylight Saving Time Change Pending Flag
     * 
     * @return True if a DST offset adjustment is imminent, otherwise False 
     * @note When appropriate, this flag is set 61 minutes before entering or exiting DST
     */
    bool getDaylightSavingTimeChangePending();

    /**
     * @brief Gets a tm struct populated with extracted date and time information
     * 
     * @return tm 
     */
    tm getTimeInfo();

    /**
     * @brief Gets the Epoch Timestamp for the extracted date and time information
     * 
     * @return time_t 
     */
    time_t getEpochTimestamp();

    /**
     * @brief Gets the Day Of Year for the extracted date
     * 
     * @return uint16_t 
     * @note Range is 0-365 where 0 is Jan 1st
     */
    uint16_t getDayOfYear();

private:
    uint8_t _bufferA[8]; // Packed array - each byte holds 8 bits of data 
    uint8_t _bufferB[8]; // Packed array - each byte holds 8 bits of data 
    time_t _cachedEpochValue = 0;

    bool readBit(const uint8_t buffer[], const uint8_t bitIndex);

    uint8_t getBcdValueFromStreamA(uint8_t leastSignificantBitIndex, uint8_t length = 4);

    bool getParityStatus(uint8_t leastSignificantBitIndex, uint8_t length = 4);

};