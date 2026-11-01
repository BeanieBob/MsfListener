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
#elif defined(CORE_TEENSY)
static IntervalTimer timer; // Create the Teensy timer object instance
// Explicitly enforce tracking the timer running state for runtime pausing
static bool timerActive = false;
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

#elif defined(CORE_TEENSY) || defined(ARDUINO_ARCH_ARM)

void onTimerTick()
{
    if (timerCallback != nullptr)
    {
        timerCallback();
    }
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
    // Set timer tick frequency to 1 MHz (1 tick = 1 microsecond)
    timer = timerBegin(1000000);

    // Link our unified callback wrapper to the hardware event
    timerAttachInterrupt(timer, &onTimerTick);

    // Fire an alarm every 1000 ticks (1000 microseconds = 1 millisecond)
    // Arguments: timer handle, ticks threshold, auto-reload (true), nest limits (0)
    timerAlarm(timer, 1000, true, 0);

    // Fire up the timer
    timerStart(timer);
#elif defined(CORE_TEENSY) || defined(ARDUINO_ARCH_ARM)
    // Set the timer interval to fire every 1000 microseconds (1 millisecond)
    // It points directly to our wrapper function
    timer.begin(onTimerTick, 1000);
    timerActive = true;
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
    setenv("TZ", "UTC0", 1);
    tzset();
#elif defined(TEENSY_CORE) || defined(ARDUINO_ARCH_ARM)
    // Default is UTC
#endif
}

void stopHardwareTimer()
{
#if (UNO_OR_MEGA)
    TIMSK1 &= ~(1 << OCIE1A); // Disable Timer 1 Interrupt
#elif (TINY2_LARGE)
    TCB0.CTRLA = 0x00;
#elif defined(ARDUINO_ARCH_ESP32)
    // TODO: TEST THIS ON ESP32
    // TODO: stop the timer and detach the interrupt
    // timerDetachInterrupt(timer);
    if (timer != nullptr)
    {
        timerStop(timer); // Built-in API pause function
    }
#elif defined(CORE_TEENSY) || defined(ARDUINO_ARCH_ARM)
    if (timerActive)
    {
        timer.end(); // Pauses the interval allocation layout completely
        timerActive = false;
    }
#else
#error "Not supported"
#endif
}