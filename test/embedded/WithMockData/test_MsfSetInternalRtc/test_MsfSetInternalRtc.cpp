#include "../../embedded.h"

const uint8_t bufferLength = 32;
char buffer[bufferLength];

MsfListener msfListener(SIGNAL_PIN, true);
RTC_DS3231 rtc;
bool rtcDetected = false;

void Test_DetectRtc()
{
    tm rtcTm;

#if defined(ARDUINO_ARCH_ESP32)    
    rtcDetected = getLocalTime(&rtcTm);
#endif
    if (rtcDetected)
    {
        int8_t dstStatus = -1;
        tmElements_t civilTmElements = DateConversion::applyCivilTimeConversion(rtcTm, dstStatus);
        formatTimeElements(civilTmElements, buffer, bufferLength, "RTC Civil Time: ");
        TEST_MESSAGE(buffer);
    }
}

void Test_SetAndReadInternalRTC()
{
#if defined(ARDUINO_ARCH_ESP32)
    tmElements_t civilTmElements = msfListener.getTmElements();
    bool msfDst = msfListener.getData().isDst;
    formatTimeElements(civilTmElements, buffer, bufferLength, "MSF Time: ");
    TEST_MESSAGE(buffer);
 
    time_t msfEpochTime = msfListener.getEpochTimestamp();
    struct timeval timeValue;
    timeValue.tv_sec = data.epochTimestamp;
    timeValue.tv_usec = 0;
    settimeofday(&timeValue, nullptr);
    delay(3000);
    tm rtcTm;
    getLocalTime(&rtcTm); // This will be UTC
    tmElements_t rtcEmElements = DateConversion::applyCivilTimeConversion(rtcTm, 0); // Straight Conversion, UTC
    formatTimeElements(rtcTmElements, buffer, bufferLength, "RTC   UTC: ");
    TEST_MESSAGE(buffer);
    time_t rtcEpochTime = makeTime(rtcEmElements);
    TEST_ASSERT_INT32_WITHIN_MESSAGE(1, rtcEpochTime, msfEpochTime+3, "RTC not set or not running.");

    int8_t dst = -1;
    tmElements_t civilTmElements = rtcTmElements;
    DateConversion::applyCivilTimeConversion(civilTmElements, dst);
    formatTimeElements(civilTmElements, buffer, bufferLength, "RTC CIVIL: ");
    TEST_MESSAGE(buffer);

    // For this test, mock msf data must observe range  1 < HOUR < 23
    uint8_t civilHour = msfDst ? (utcTmElements.Hour + 1) : utcTmElements.Hour;
    TEST_ASSERT_EQUAL_UINT8_MESSAGE( civilTmElements.Hour, civilHour, "BST hour difference incorrect.");
#endif    
}

void setup()
{
    UNITY_BEGIN();
    delay(3000);
    RUN_TEST(Test_DetectRtc);

    if (!rtcDetected){
        TEST_MESSAGE("No Internal RTC on this board.");
        UNITY_END();
    }

    uint8_t stubA[] = {0x00, 0x00, 0xC8, 0x00, 0x48, 0x89, 0x0A, 0x00};

    stubA[3] = 0x31; // 2027-03-01 12:15:00
    msfListener.__testStub(stubA);
    TEST_MESSAGE(" ----- TESTING 2027-03-01 12:15:00 GMT");
    RUN_TEST(Test_SetAndReadInternalRTC);

    stubA[3] = 0x39; // 2027-07-01 12:15:00
    msfListener.__testStub(stubA, true);
    TEST_MESSAGE(" ----- TESTING 2027-07-01 12:15:00 BST");
    RUN_TEST(Test_SetAndReadInternalRTC);

    stubA[3] = 0x23; // 2027-11-01 12:15:00
    msfListener.__testStub(stubA);
    TEST_MESSAGE(" ----- TESTING 2027-11-01 12:15:00 GMT");
    RUN_TEST(Test_SetAndReadInternalRTC);

    UNITY_END();
}

void loop() {}