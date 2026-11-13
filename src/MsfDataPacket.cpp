/**
 * @file MsfDataPacket.cpp
 * @author Tony Brophy
 * @brief Implementation file for the MsfDataPacket class which manages time signal data
 *
 */
#include "MsfDataPacket.h"
#include "MsfListener_Hal.h"

const uint16_t CENTURY = 2000;

void ISR_ATTR MsfDataPacket::setData(const uint8_t a[], const uint8_t b[])
{
    memcpy(this->_bufferA, a, 8);
    memcpy(this->_bufferB, b, 8);
    this->_cachedEpochValue = 0;
}

bool ISR_ATTR MsfDataPacket::parityCheck()
{
    // Year Parity
    if (!(this->getParityStatus(24, 8) ^ this->readBit(this->_bufferB, 54)))
        return false;
    // Date Parity
    if (!(this->getParityStatus(35, 11) ^ this->readBit(this->_bufferB, 55)))
        return false;
    // Day of week Parity
    if (!(this->getParityStatus(38, 3) ^ this->readBit(this->_bufferB, 56)))
        return false;
    // Time Parity
    if (!(this->getParityStatus(51, 13) ^ this->readBit(this->_bufferB, 57)))
        return false;

    return true;
}

uint16_t MsfDataPacket::getYear()
{
    return CENTURY + getBcdValueFromStreamA(24, 8);
}

uint8_t MsfDataPacket::getMonth()
{
    return getBcdValueFromStreamA(29, 5);
}

uint8_t MsfDataPacket::getDay()
{
    return getBcdValueFromStreamA(35, 6);
}

uint8_t MsfDataPacket::getDayOfWeek()
{
    return getBcdValueFromStreamA(38, 3);
}

uint8_t MsfDataPacket::getHour()
{
    return getBcdValueFromStreamA(44, 6);
}

uint8_t MsfDataPacket::getMinute()
{
    return getBcdValueFromStreamA(51, 7);
}

bool MsfDataPacket::getDaylightSavingTimeFlag()
{
    return this->_bufferB[58];
}

bool MsfDataPacket::getDaylightSavingTimeChangePending()
{
    return this->_bufferB[53];
}

tm MsfDataPacket::getTimeInfo()
{
    tm timeinfo;
    timeinfo.tm_year = this->getYear() - 1900; // Years since 1900
    timeinfo.tm_mon = this->getMonth() - 1;    //  Months since January (0-11)
    timeinfo.tm_mday = this->getDay();
    timeinfo.tm_hour = this->getHour();
    timeinfo.tm_min = this->getMinute();
    timeinfo.tm_sec = 0;
    // Time zone is GMT+0, DST offset is provided in seconds
    timeinfo.tm_isdst = this->getDaylightSavingTimeFlag() ? 3600 : 0;
    this->_cachedEpochValue = mktime(&timeinfo); // This will populate remaining fields and return epoch value
    return timeinfo;
}

time_t MsfDataPacket::getEpochTimestamp()
{
    if (this->_cachedEpochValue == 0)
      this->getTimeInfo();
    time_t epochTimestamp = this->_cachedEpochValue;

#ifdef UNIX_OFFSET
    epochTimestamp += UNIX_OFFSET;
#endif

    return epochTimestamp;
}

uint16_t MsfDataPacket::getDayOfYear()
{
    return this->getTimeInfo().tm_yday;
}

bool MsfDataPacket::readBit(const uint8_t buffer[], const uint8_t bitIndex)
{
    return (buffer[bitIndex / 8] >> (bitIndex % 8)) & 1;
}

uint8_t MsfDataPacket::getBcdValueFromStreamA(uint8_t leastSignificantBitIndex, uint8_t length)
{
    uint8_t value = 0;
    for (uint8_t i = 0; i < length; i++){
        uint8_t bcdPosition = i % 4; 
        uint8_t bcdWeight = i > 3 ? 10 : 1;
        uint8_t bitIndex = leastSignificantBitIndex - i;
        value += (this->readBit(this->_bufferA, bitIndex) ? 1 << bcdPosition : 0) * bcdWeight;
    }
    return value;
}

bool MsfDataPacket::getParityStatus(uint8_t leastSignificantBitIndex, uint8_t length)
{
    bool parity = false;
    for (uint8_t i = 0; i < length; i++)
    {
        uint8_t bitIndex = leastSignificantBitIndex - i;
        parity ^= this->readBit(this->_bufferA, bitIndex);
    }
    return parity;
}
