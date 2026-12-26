/**
 * @file DateUtility.h
 * @author Tony Brophy
 * @brief Header file for the DateUtility namespace which provides useful date related algorithms
 *
 */
#pragma once
#include <stdint.h>

namespace DateUtility {

    /**
     * @brief Returns the day of the week for the provided date using Sakamoto's Algorithm
     * 
     * @param y Year (four digits)
     * @param m Month (1-12)
     * @param d Day of the month (1-31)
     * 
     * @return uint8_t 
     * @note Range is 0-6 where 0 is Sunday
     * @note Input parameters are assumed to be UTC
     */
    uint8_t dayOfTheWeek(uint16_t y, uint8_t m, uint8_t d);

    /**
     * @brief Returns the day of the year for the provided date 
     * 
     * @param y Year (four digits)
     * @param m Month (1-12)
     * @param d Day of the month (1-31)
     * 
     * @return uint16_t 
     * @note Range is 0-365 where 0 is 1st Jan
     * @note Input parameters are assumed to be UTC
     */
    uint16_t dayOfTheYear(uint16_t y, uint8_t m, uint8_t d);

    /**
     * @brief Checks the daylight savings time status of the date and time provided
     * 
     * @param y Year (four digits)
     * @param m Month (1-12)
     * @param d Day of the month (1-31)
     * @param hour Hour (0-23)
     * 
     * @return True if daylight savings time is in effect, otherwise false 
     * @note Input parameters are assumed to be UTC
     * @note The algorithm applied is valid for UK & Ireland and most of Western Europe:
     * DST begins at 01:00 UTC on last Sunday of March.
     * DST ends at 01:00 UTC on last Sunday of October.
     */
    bool isDaylightSavings(uint16_t year, uint8_t month, uint8_t day, uint8_t hour);

 }