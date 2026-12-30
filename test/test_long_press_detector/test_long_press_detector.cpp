#include <unity.h>

#include "long_press_detector.h"

namespace
{
    constexpr uint32_t HOLD_MS = 5000;
}  // namespace

void setUp() {}
void tearDown() {}

void test_never_fires_while_released()
{
    LongPressDetector detector(HOLD_MS);
    TEST_ASSERT_FALSE(detector.update(false, 0));
    TEST_ASSERT_FALSE(detector.update(false, 10000));
}

void test_does_not_fire_before_the_hold_time()
{
    LongPressDetector detector(HOLD_MS);
    detector.update(true, 1000);
    TEST_ASSERT_FALSE(detector.update(true, 1000 + HOLD_MS - 1));
}

void test_fires_once_the_hold_time_is_reached()
{
    LongPressDetector detector(HOLD_MS);
    detector.update(true, 1000);
    TEST_ASSERT_TRUE(detector.update(true, 1000 + HOLD_MS));
}

void test_fires_only_once_per_press()
{
    LongPressDetector detector(HOLD_MS);
    detector.update(true, 0);
    detector.update(true, HOLD_MS);
    TEST_ASSERT_FALSE(detector.update(true, HOLD_MS + 1000));
}

void test_a_short_press_does_not_count_toward_the_next_one()
{
    LongPressDetector detector(HOLD_MS);
    detector.update(true, 0);
    detector.update(false, 3000);
    detector.update(true, 4000);
    TEST_ASSERT_FALSE(detector.update(true, 4000 + HOLD_MS - 1));
    TEST_ASSERT_TRUE(detector.update(true, 4000 + HOLD_MS));
}

void test_can_fire_again_after_release()
{
    LongPressDetector detector(HOLD_MS);
    detector.update(true, 0);
    detector.update(true, HOLD_MS);
    detector.update(false, HOLD_MS + 100);
    detector.update(true, HOLD_MS + 200);
    TEST_ASSERT_TRUE(detector.update(true, HOLD_MS + 200 + HOLD_MS));
}

void test_works_across_the_clock_wrap()
{
    LongPressDetector detector(HOLD_MS);
    const uint32_t beforeWrap = UINT32_MAX - 1000;
    detector.update(true, beforeWrap);

    TEST_ASSERT_FALSE(detector.update(true, 2000));
    TEST_ASSERT_TRUE(detector.update(true, HOLD_MS));
}

void test_reports_how_long_the_button_has_been_held()
{
    LongPressDetector detector(HOLD_MS);
    TEST_ASSERT_EQUAL_UINT32(0, detector.heldMs(500));
    detector.update(true, 1000);
    TEST_ASSERT_EQUAL_UINT32(2000, detector.heldMs(3000));
    detector.update(false, 3100);
    TEST_ASSERT_EQUAL_UINT32(0, detector.heldMs(3200));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_never_fires_while_released);
    RUN_TEST(test_does_not_fire_before_the_hold_time);
    RUN_TEST(test_fires_once_the_hold_time_is_reached);
    RUN_TEST(test_fires_only_once_per_press);
    RUN_TEST(test_a_short_press_does_not_count_toward_the_next_one);
    RUN_TEST(test_can_fire_again_after_release);
    RUN_TEST(test_works_across_the_clock_wrap);
    RUN_TEST(test_reports_how_long_the_button_has_been_held);
    return UNITY_END();
}
