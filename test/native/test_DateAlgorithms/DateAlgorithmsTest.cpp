#include <unity.h>
#include "DateUtility.h"

// Day Of Week tests

void Test_Easter_1916_is_Sunday() {
    uint8_t dow = DateUtility::dayOfTheWeek(1916, 4, 23);
    TEST_ASSERT_TRUE(dow == 0);
}

void Test_911_is_Tuesday() {
    uint8_t dow = DateUtility::dayOfTheWeek(2001, 9, 11);
    TEST_ASSERT_TRUE(dow == 2);
}

// Day Of Year tests

void Test_Jan_01_2000_is_dayofyear_0() {
    uint8_t doy = DateUtility::dayOfTheYear(2000, 1, 1);
    TEST_ASSERT_TRUE(doy == 0);
}

void Test_Jul_4_2026_is_dayofyear_184() {
    uint16_t doy = DateUtility::dayOfTheYear(2026, 7, 4);
    TEST_ASSERT_TRUE(doy == 184);
}

// Daylight savings time tests

void Test_2026_02_01_is_Standard_Time(){
    bool isDst = DateUtility::isDaylightSavings(2026, 2, 1, 12);
    TEST_ASSERT_FALSE(isDst);
}

void Test_2026_03_29_00_is_Standard_Time(){
    bool isDst = DateUtility::isDaylightSavings(2026, 3, 29, 0);
    TEST_ASSERT_FALSE(isDst);
};

void Test_2026_03_29_02_is_DaylightSavings_Time(){
    bool isDst = DateUtility::isDaylightSavings(2026, 3, 29, 2);
    TEST_ASSERT_TRUE(isDst);
};

void Test_2026_07_01_is_DaylightSavings_Time(){
    bool isDst = DateUtility::isDaylightSavings(2026, 7, 1, 12);
    TEST_ASSERT_TRUE(isDst);
}

void Test_2026_10_25_00_is_DaylightSavings_Time(){
    bool isDst = DateUtility::isDaylightSavings(2026, 10, 25, 0);
    TEST_ASSERT_TRUE(isDst);
};

void Test_2026_10_25_02_is_Standard_Time(){
    bool isDst = DateUtility::isDaylightSavings(2026, 10, 25, 2);
    TEST_ASSERT_FALSE(isDst);
};

void Test_2026_11_01_is_Standard_Time(){
    bool isDst = DateUtility::isDaylightSavings(2026, 11, 1, 12);
    TEST_ASSERT_FALSE(isDst);
}

int main(int argc, char **argv) {
    UNITY_BEGIN();

    RUN_TEST(Test_Easter_1916_is_Sunday);
    RUN_TEST(Test_911_is_Tuesday);

    RUN_TEST(Test_Jan_01_2000_is_dayofyear_0);
    RUN_TEST(Test_Jul_4_2026_is_dayofyear_184);

    RUN_TEST(Test_2026_02_01_is_Standard_Time);
    RUN_TEST(Test_2026_03_29_00_is_Standard_Time);
    RUN_TEST(Test_2026_03_29_02_is_DaylightSavings_Time);
    RUN_TEST(Test_2026_07_01_is_DaylightSavings_Time);
    RUN_TEST(Test_2026_10_25_00_is_DaylightSavings_Time);
    RUN_TEST(Test_2026_10_25_02_is_Standard_Time);
    RUN_TEST(Test_2026_11_01_is_Standard_Time);

    RUN_TEST(Test_2026_03_29_00_is_Standard_Time);

    return UNITY_END();
}
