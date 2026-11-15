/**
 * @file MsfListener_Hal.cpp
 * @author Tony Brophy
 * @brief Implementation file for the Hardware abstraction layer for MsfListener
 *
 */

#include <Arduino.h>
#include "MsfListener_Hal.h"
#include <time.h>

static TimerCallback timerCallback = nullptr;

#if defined(ARDUINO_ARCH_ESP32)
static hw_timer_t *timer = nullptr;
#endif

#if (UNO_OR_MEGA)

ISR(TIMER1_COMPA_vect)
{
    if (timerCallback != nullptr)
    {
        timerCallback();
    }
}

#elif (TINY2_LARGE)

ISR(TCB0_INT_vect)
{
    TCB0.INTFLAGS = TCB_CAPT_bm; // Clear interrupt flag
    if (timerCallback != nullptr)
    {
        timerCallback(); // Run the generic user code
    }
}

#elif defined(ARDUINO_ARCH_ESP32)

void ARDUINO_ISR_ATTR onTimerTick()
{
    if (timerCallback != nullptr)
        timerCallback();
}

#else
#error "Not supported"
#endif

void startHardwareTimer(TimerCallback callback)
{
    timerCallback = callback;
    cli(); // Clear global interrupts

#if (UNO_OR_MEGA)
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;
    TCCR1B |= (1 << WGM12);              // Clear Timer on Compare
    TCCR1B |= (1 << CS11) | (1 << CS10); // Prescaler = 64
    OCR1A = 249;                         // 1ms @ 16MHz: (16000000 / (64 * 1000)) - 1 = 249
    TIFR1 |= (1 << OCF1A);               // Clear pending
    TIMSK1 |= (1 << OCIE1A);             // Enable Timer 1 Interrupt
#elif (TINY2_LARGE)
    TCB0.CTRLA = 0x00; // Disable
    TCB0.CTRLB = 0x00; // Set to Periodic Interrupt Mode
    TCB0.CNT = 0;
    TCB0.CCMP = 20000;          // For 20MHz clock
    TCB0.INTCTRL = TCB_CAPT_bm; // Enable Capture/Interrupt
    TCB0.CTRLA = TCB_ENABLE_bm; // Enable Timer with CLK_PER (no prescaler)
#elif defined(ARDUINO_ARCH_ESP32)

    stopHardwareTimer();

    // Set timer tick frequency to 1 MHz (1 tick = 1 microsecond)
    timer = timerBegin(1000000);
    timerAttachInterrupt(timer, &onTimerTick);

    // Arguments: timer handle, ticks threshold, auto-reload (true), nest limits (0)
    timerAlarm(timer, 1000, true, 0);
    timerStart(timer);
#else
#error "Not supported"
#endif

    sei(); // Enable global interrupts
}

void configureTimeZone()
{
#if (UNO_OR_MEGA)
    set_zone(0);
    set_dst(NULL);
#elif (TINY2_LARGE)
    set_zone(0);
    set_dst(NULL);
#elif defined(ARDUINO_ARCH_ESP32)
    setenv("TZ", "GMT0BST,M3.5.0/1,M10.5.0/2", 1);
    tzset();
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo))
    {
        // Set fallback time to 2020-01-01 00:00:00
        struct timeval tv = {1577836800, 0};
        settimeofday(&tv, nullptr);
    }
#else
    // Default is UTC
#endif
}

void ISR_ATTR stopHardwareTimer()
{
#if (UNO_OR_MEGA)
    TIMSK1 &= ~(1 << OCIE1A); // Disable Timer 1 Interrupt
#elif (TINY2_LARGE)
    TCB0.CTRLA = 0x00;
#elif defined(ARDUINO_ARCH_ESP32)
    if (timer != nullptr)
    {
        timerEnd(timer);
        timer = nullptr;
    }
#else
#error "Not supported"
#endif
}

void processDaylightSavingTime(tm *timeinfo, bool dstFlag)
{
#ifdef ARDUINO_ARCH_ESP32
  // For ESP32, the provided local time and tz settings will automatically produce the correct epoch value
  timeinfo->tm_isdst = -1;
#else
  // For AVR, the tz mechanism cannot be relied upon. Providing the seconds offset here gives the correct result
  // This guarantees that both the epoch value and local time are correct
  timeinfo->tm_isdst = dstFlag ? 3600 : 0;
#endif
}