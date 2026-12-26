/**
 * @file DateUtility.cpp
 * @author Tony Brophy
 * @brief Implementation file for the DateUtility namespace
 *
 */

#include "DateUtility.h"

namespace DateUtility {

    uint8_t dayOfTheWeek(uint16_t y, uint8_t m, uint8_t d) {
        static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
        
        // If the month is January or February, shift the year back by 1
        if (m < 3) {
            y -= 1;
        }    
        return (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;
    }

    uint16_t dayOfTheYear(uint16_t y, uint8_t m, uint8_t d) {
        static const int monthDays[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
        bool isLeapYear = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
        int16_t dayOfYear = monthDays[m-1] + d - 1;
        if (isLeapYear && m > 2) {
            dayOfYear += 1;
        }
        return dayOfYear;
    }

    bool isDaylightSavings(uint16_t year, uint8_t month, uint8_t day, uint8_t hour) {
        if (month < 3 || month > 10) return false;
        if (month > 3 && month < 10) return true;   

        // March Transition: Last Sunday of March at 01:00 UTC
        if (month == 3) {
            if (day < 25) return false;
            int lastSunday = 31 - dayOfTheWeek(year, 3, 31);
            if (day < lastSunday) return false;
            if (day > lastSunday) return true;
            return (hour >= 1);
        }

        // October Transition: Last Sunday of October at 01:00 UTC
        if (month == 10) {
            if (day < 25) return true;
            int lastSunday = 31 - dayOfTheWeek(year, 10, 31);
            if (day < lastSunday) return true;
            if (day > lastSunday) return false;
            return (hour < 1);
        }
        return false;
    }

}