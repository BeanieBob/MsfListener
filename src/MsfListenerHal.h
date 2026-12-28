/**
 * @file MsfListenerHal.h
 * @author Tony Brophy
 * @brief Header file for the hardware abstraction layer for MsfListener
 *
 */

#pragma once
#include <Arduino.h>

namespace MsfListenerHal {

    #if defined(__AVR_ATtiny1624__) || defined(__AVR_ATtiny3224__) || \
        defined(__AVR_ATtiny1626__) || defined(__AVR_ATtiny3226__) || \
        defined(__AVR_ATtiny1627__) || defined(__AVR_ATtiny3227__)
    #define TINY2_LARGE 1
    #else
    #define TINY2_LARGE 0
    #endif

    #if defined(__AVR_ATmega168P__) || defined(__AVR_ATmega328P__) || defined(__AVR_ATmega2560__)
    #define UNO_OR_MEGA 1
    #else
    #define UNO_OR_MEGA 0
    #endif

    #if defined(ARDUINO_ARCH_ESP32)
    #define ISR_ATTR ARDUINO_ISR_ATTR
    #else
    #define ISR_ATTR
    #endif

    typedef void (*TimerCallback)();

    void startHardwareTimer(TimerCallback callback);

    void stopHardwareTimer();

}