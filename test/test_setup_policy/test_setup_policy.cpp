#include <unity.h>

#include "setup_policy.h"

void setUp() {}
void tearDown() {}

void test_opens_on_first_boot()
{
    TEST_ASSERT_TRUE(shouldOpenPortal(false, false, false));
}

void test_opens_when_the_location_is_missing()
{
    TEST_ASSERT_TRUE(shouldOpenPortal(false, true, false));
}

void test_opens_when_no_wifi_is_saved()
{
    TEST_ASSERT_TRUE(shouldOpenPortal(true, false, false));
}

void test_opens_when_setup_was_requested()
{
    TEST_ASSERT_TRUE(shouldOpenPortal(true, true, true));
}

void test_stays_closed_when_everything_is_saved()
{
    TEST_ASSERT_FALSE(shouldOpenPortal(true, true, false));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_opens_on_first_boot);
    RUN_TEST(test_opens_when_the_location_is_missing);
    RUN_TEST(test_opens_when_no_wifi_is_saved);
    RUN_TEST(test_opens_when_setup_was_requested);
    RUN_TEST(test_stays_closed_when_everything_is_saved);
    return UNITY_END();
}
