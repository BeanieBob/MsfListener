/**
 * @file DateConversion.cpp
 * @author Tony Brophy
 * @brief Implementation file for the DateConversion namespace
 *
 */

#include "DateConversion.h"
#include "DateUtility.h"

namespace DateConversion {

  tm elementsDateTimeToTm(tmElements_t tmElements){
    tm tmInfo;
    tmInfo.tm_year = tmElements.Year + 70; // 1900+ vs 1970+
    tmInfo.tm_mon = tmElements.Month - 1;
    tmInfo.tm_mday = tmElements.Day;
    tmInfo.tm_hour = tmElements.Hour;
    tmInfo.tm_min = tmElements.Minute;
    tmInfo.tm_sec = tmElements.Second;
    return tmInfo; 
  }

  tm applyCivilTimeConversion(tmElements_t &tmElements, int8_t &dstStatus)
  {
    if (dstStatus == -1) { 
      dstStatus = DateUtility::isDaylightSavings(
        tmElements.Year+1970, tmElements.Month, tmElements.Day, tmElements.Hour) ? 1 : 0;
    }
    if (dstStatus == 1){
      time_t epoch = makeTime(tmElements);
      epoch += SECS_PER_HOUR;
      breakTime(epoch, tmElements);
    }
    tm tmInfo = elementsDateTimeToTm(tmElements);
    tmInfo.tm_isdst = dstStatus;
    const uint16_t year = 1900 + tmInfo.tm_year;
    tmInfo.tm_wday = DateUtility::dayOfTheWeek(year, tmElements.Month, tmElements.Day);
    tmInfo.tm_yday = DateUtility::dayOfTheYear(year, tmElements.Month, tmElements.Day);
    return tmInfo;
  };

  tmElements_t applyCivilTimeConversion(tm &tmInfo, int8_t &dstStatus){   
    tmElements_t tmElements;
    tmElements.Year = tmInfo.tm_year - 70; // 1970+ vs 1900+
    tmElements.Month = tmInfo.tm_mon + 1;
    tmElements.Day = tmInfo.tm_mday;
    tmElements.Hour = tmInfo.tm_hour;
    tmElements.Minute = tmInfo.tm_min;
    tmElements.Second = tmInfo.tm_sec;
    tmInfo = applyCivilTimeConversion(tmElements, dstStatus);
    tmElements.Wday = tmInfo.tm_wday + 1;
    return tmElements;
  }

}
