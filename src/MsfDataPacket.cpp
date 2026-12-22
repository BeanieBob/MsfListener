/**
 * @file MsfDataPacket.cpp
 * @author Tony Brophy
 * @brief Implementation file for the MsfDataPacket class which manages time signal data
 *
 */
#include <string.h>
#include "MsfDataPacket.h"
#include "MsfListenerHal.h"

const uint16_t CENTURY = 2000;

void ISR_ATTR MsfDataPacket::setData(const uint8_t a[], const uint8_t b[])
{
    memcpy(this->_bufferA, a, 8);
    memcpy(this->_bufferB, b, 8);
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
    return this->readBit(this->_bufferB, 58);
}

bool MsfDataPacket::getDaylightSavingTimeChangePending()
{
    return this->readBit(this->_bufferB, 53);
}

bool MsfDataPacket::readBit(const uint8_t buffer[], const uint8_t bitIndex)
{
    return (buffer[bitIndex / 8] >> (bitIndex % 8)) & 1;
}

uint8_t MsfDataPacket::getBcdValueFromStreamA(uint8_t leastSignificantBitIndex, uint8_t length)
{
    uint8_t value = 0;
    for (uint8_t i = 0; i < length; i++)
    {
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
