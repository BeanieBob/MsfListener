// BUILD_TIME is injected with current epoch timestamp when this test is built
#ifndef BUILD_TIME
#define BUILD_TIME 0UL
#endif

#include "../../embedded.h"

MsfListener msfListener(SIGNAL_PIN, true);

void Test_ListenerCanReceive()
{
    TEST_MESSAGE("Waiting for data ... ");
    msfListener.setEnablePin(ENABLE_PIN);
    Serial.flush();
    msfListener.grab();
    uint8_t waitSeconds = 0;
    const uint8_t maxWaitSeconds = 200;
    while (waitSeconds < maxWaitSeconds)
    {
        if (msfListener.hasJustCompleted()) break;
        delay(1000);
        waitSeconds++;
        if (waitSeconds % 15) continue;

        // Provide feedback every 15 seconds
        if (msfListener.getTrackingStatus()) TEST_MESSAGE("Tracking ...");
        else TEST_MESSAGE("Awaiting minute-marker ...");
        Serial.flush();        
    }
    TEST_ASSERT_TRUE_MESSAGE(msfListener.getData().isValid, "Invalid MSF data.");
}

void Test_ListenerDiagnosticsOK()
{
    TEST_ASSERT_EQUAL_UINT16_MESSAGE(0, msfListener.getPacketErrorCode(), "Diagnostics error.");
}

void Test_ListenerDataIsCorrect()
{
    time_t correctEpoch = BUILD_TIME + (millis() / 1000);
    time_t msfTime = msfListener.getEpochTimestamp();
    TEST_ASSERT_INT32_WITHIN_MESSAGE(100, correctEpoch, msfTime, "Decoded MSF and PC time mismatch.");
}

void setup()
{
    UNITY_BEGIN();
    delay(3000);
    RUN_TEST(Test_ListenerCanReceive);
    RUN_TEST(Test_ListenerDiagnosticsOK);
    RUN_TEST(Test_ListenerDataIsCorrect);
    UNITY_END();
}

void loop() {}