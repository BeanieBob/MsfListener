/**
 * @file DateConversion.h
 * @author Tony Brophy
 * @brief Header file for the DateConversion class which provides date conversion functionality 
 *
 */
#pragma once
#include <stdint.h>
#include <time.h>
#include <TimeLib.h>

/**
 * @brief The DateConversion class provides functions to convert between multiple common date representations
 */
class DateConversion {
public:

/**
     * @brief Utility to copy the date and time fields from a tmElements_t type to a tm type representation
     * 
     * @param tmElements The date and time being transformed
     * @return tm
     * @note The output tm is a simple date and time representation of the provided tmElements parameter.
     * The fields tm_isDst, tm_wday and tm_yday are not populated.
     */
    tm elementsDateTimeToTm(tmElements_t tmElements);

    /**
     * @brief Utility to provide Civil Time representation in both tm and tmElements_t type structs
     * when supplied with current UTC in tm format.
     * 
     * @param tmElements Current UTC time as a tmElements_t struct. This value will be modified during DST period.
     * @param dstStatus Current status of DST. 0: DST is not active. 1: DST is active. -1: DST will be 
     * calculated using an algorithm and the value of this flag will be modified accordingly.
     * @return tm
     * @note Supplied Date and Time must be UTC. All tm fields in the return value are populated.
     */
    tm applyCivilTimeConversion(tmElements_t &tmElements, uint8_t &dstStatus);

    /**
     * @brief Utility to provide Civil Time representation in both tm and tmElements_t type structs
     * when supplied with current UTC in tmElements_t format.
     * 
     * @param tmInfo Current UTC time as a tm struct. This value will be modified during DST period.
     * @param dstStatus Current status of DST. 0: DST is not active. 1: DST is active. -1: DST will be 
     * calculated using an algorithm and the value of this flag will be modified accordingly.
     * @return tmElements_t
     * @note Supplied Date and Time must be UTC. The input value of tm_isDst is ignored in favour of the 
     * dstStatus paramter. All tm fields in the modified value are populated.
     */    
    tmElements_t applyCivilTimeConversion(tm &tmInfo, uint8_t &dstStatus);

};