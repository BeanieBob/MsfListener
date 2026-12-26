#include "../../embedded.h"

const uint8_t bufferLength = 32;
char buffer[bufferLength];

MsfListener msfListener(SIGNAL_PIN, true);
RTC_DS3231 rtc;
bool rtcDetected = false;

void Test_DetectRtc()
{
    rtcDetected = rtc.begin();
    TEST_ASSERT_TRUE_MESSAGE(rtcDetected, "External RTC not detected");
}

void Test_SetAndReadExternalRTC()
{
    tmElements_t civilTmElements = msfListener.getTmElements();
    bool msfDst = msfListener.getData().isDst;
    formatTimeElements(civilTmElements, buffer, bufferLength, "MSF Time: ");
    TEST_MESSAGE(buffer);
 
    time_t msfEpochTime = msfListener.getEpochTimestamp();
    rtc.adjust(DateTime(msfEpochTime));
    delay(3000);
    time_t rtcEpochTime = rtc.now().unixtime();
    TEST_ASSERT_INT32_WITHIN_MESSAGE(1, rtcEpochTime, msfEpochTime+3, "RTC not set or not running.");

    tmElements_t utcTmElements;
    breakTime(rtcEpochTime, utcTmElements);
    formatTimeElements(utcTmElements, buffer, bufferLength, "RTC   UTC: ");
    TEST_MESSAGE(buffer);
    int8_t dst = -1;
    civilTmElements = utcTmElements;
    DateConversion::applyCivilTimeConversion(civilTmElements, dst);
    formatTimeElements(civilTmElements, buffer, bufferLength, "RTC CIVIL: ");
    TEST_MESSAGE(buffer);

    // For this test, mock msf data must observe range  1 < HOUR < 23
    uint8_t civilHour = msfDst ? (utcTmElements.Hour + 1) : utcTmElements.Hour;
    TEST_ASSERT_EQUAL_UINT8_MESSAGE( civilTmElements.Hour, civilHour, "BST hour difference incorrect.");
}

void setup()
{
    UNITY_BEGIN();
    delay(3000);
    RUN_TEST(Test_DetectRtc);

    uint8_t stubA[] = {0x00, 0x00, 0xC8, 0x00, 0x48, 0x89, 0x0A, 0x00};

    stubA[3] = 0x31; // 2027-03-01 12:15:00
    msfListener.__testStub(stubA);
    TEST_MESSAGE(" ----- TESTING 2027-03-01 12:15:00 GMT");
    RUN_TEST(Test_SetAndReadExternalRTC);

    stubA[3] = 0x39; // 2027-07-01 12:15:00
    msfListener.__testStub(stubA, true);
    TEST_MESSAGE(" ----- TESTING 2027-07-01 12:15:00 BST");
    RUN_TEST(Test_SetAndReadExternalRTC);

    stubA[3] = 0x23; // 2027-11-01 12:15:00
    msfListener.__testStub(stubA);
    TEST_MESSAGE(" ----- TESTING 2027-11-01 12:15:00 GMT");
    RUN_TEST(Test_SetAndReadExternalRTC);

    UNITY_END();
}

void loop() {}