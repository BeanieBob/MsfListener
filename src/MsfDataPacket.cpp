/**
 * @file MsfDataPacket.cpp
 * @author Tony Brophy
 * @brief Implementation file for the MsfDataPacket class which manages time signal data
 * 
 */
#include "MsfDataPacket.h"

const uint16_t CENTURY = 2000;

void MsfDataPacket::setData(bool a[], bool b[]) {
    memcpy(this->_A, a, 60 * sizeof(bool));
    memcpy(this->_B, b, 60 * sizeof(bool));

}

bool MsfDataPacket::parityCheck() {
    // Year Parity
    if (!(this->getParityStatus(24,8) ^ this->_B[54]))
      return false;
    // Date Parity
    if (!(this->getParityStatus(35,11) ^ this->_B[55]))
      return false;
    // Day of week Parity
    if (!(this->getParityStatus(38,3) ^ this->_B[56]))
      return false;
    // Time Parity
    if (!(this->getParityStatus(51,13) ^ this->_B[57]))
      return false;    

    return true;
}

uint16_t MsfDataPacket::getYear() {
    return CENTURY + getBcdValueFromStreamA(24,8);
}

uint8_t MsfDataPacket::getMonth() {
    return getBcdValueFromStreamA(29,5);
}

uint8_t MsfDataPacket::getDay() {        
    return getBcdValueFromStreamA(35,6);
}

uint8_t MsfDataPacket::getDayOfWeek() {
    return getBcdValueFromStreamA(38,3);
}

uint8_t MsfDataPacket::getHour() {        
    return getBcdValueFromStreamA(44,6);
}

uint8_t MsfDataPacket::getMinute() {        
    return getBcdValueFromStreamA(51, 7);
}

bool MsfDataPacket::getDaylightSavingTimeFlag(){
    return this->_B[58];
}

bool MsfDataPacket::getDaylightSavingTimeChangePending(){
    return this->_B[53];
}

tm MsfDataPacket::getTimeInfo() {  

    // Time zone is GMT+0, DST offset will be provided in seconds
    set_zone(0);
    set_dst(NULL);

    tm timeinfo;
    timeinfo.tm_year = this->getYear() - 1900; // Years since 1900
    timeinfo.tm_mon  = this->getMonth() - 1; //  Months since January (0-11)
    timeinfo.tm_mday = this->getDay();
    timeinfo.tm_hour = this->getHour();
    timeinfo.tm_min  = this->getMinute();
    timeinfo.tm_sec  = 0;
    timeinfo.tm_isdst = this->getDaylightSavingTimeFlag() ? 3600:0;
    this->_cachedEpochValue =  mktime(&timeinfo); // This will populate remaining fields and return epoch value
    return timeinfo;
}

time_t MsfDataPacket::getEpochTimestamp() {    
    this->getTimeInfo();
    // TODO: Check if this is just required for AVR or is this offset always right
    return this->_cachedEpochValue + UNIX_OFFSET;
}

uint16_t MsfDataPacket::getDayOfYear() {
    return this->getTimeInfo().tm_yday;
}

uint16_t MsfDataPacket::getBcdValueFromStreamA(uint8_t leastSignificantBitIndex, uint8_t length = 4) {
    uint8_t value = 0;
    for (uint8_t i = 0; i < length; i++){
        uint8_t bcdPosition = i % 4; 
        uint8_t bcdWeight = i > 3 ? 10 : 1;
        value +=  (this->_A[leastSignificantBitIndex-i] ? 1 << bcdPosition : 0) * bcdWeight;
    }
    return value;
}

bool MsfDataPacket::getParityStatus(uint8_t leastSignificantBitIndex, uint8_t length = 4) {
    bool value = false;
    for (uint8_t i = 0; i < length; i++){
        value ^=  this->_A[leastSignificantBitIndex-i];
    }
    return value;
}

