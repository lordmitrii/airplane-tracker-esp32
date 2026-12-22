#include <unity.h>

#include "display_model.h"

namespace
{
    PollResult found(const char* callsign)
    {
        PollResult result;
        result.status = PollStatus::Found;
        result.nearest = Aircraft{callsign, "B738", 5000, false, 0.0, 0.0};
        return result;
    }

    PollResult withStatus(PollStatus status)
    {
        PollResult result;
        result.status = status;
        return result;
    }

    const char* title(const DisplayModel& model)
    {
        return model.screen().lines[2].text.c_str();
    }

    const char* middle(const DisplayModel& model)
    {
        return model.screen().lines[1].text.c_str();
    }
}  // namespace

void setUp() {}
void tearDown() {}

void test_shows_the_found_flight()
{
    DisplayModel model;
    model.onPoll(found("RYR1"), "", 0);
    TEST_ASSERT_EQUAL_STRING("RYR1", title(model));
}

void test_shows_the_idle_text_when_nothing_is_airborne()
{
    DisplayModel model;
    model.onPoll(withStatus(PollStatus::NothingAirborne), "Hello", 0);
    TEST_ASSERT_EQUAL_STRING("Hello", middle(model));
}

void test_a_poll_that_is_not_due_changes_nothing()
{
    DisplayModel model;
    model.onPoll(found("RYR1"), "", 0);
    model.onPoll(withStatus(PollStatus::NotDue), "", 5000);
    TEST_ASSERT_EQUAL_STRING("RYR1", title(model));
}

void test_a_few_failures_keep_the_last_flight()
{
    DisplayModel model;
    model.onPoll(found("RYR1"), "", 0);
    for (int i = 0; i < 3; ++i)
    {
        model.onPoll(withStatus(PollStatus::RequestFailed), "", 0);
    }
    TEST_ASSERT_EQUAL_STRING("RYR1", title(model));
}

void test_repeated_failures_show_a_warning()
{
    DisplayModel model;
    model.onPoll(found("RYR1"), "", 0);
    for (int i = 0; i < 4; ++i)
    {
        model.onPoll(withStatus(PollStatus::RequestFailed), "", 0);
    }
    TEST_ASSERT_EQUAL_STRING("NO DATA", middle(model));
}

void test_a_success_resets_the_failure_count()
{
    DisplayModel model;
    for (int i = 0; i < 3; ++i)
    {
        model.onPoll(withStatus(PollStatus::RequestFailed), "", 0);
    }
    model.onPoll(found("RYR1"), "", 0);
    model.onPoll(withStatus(PollStatus::RequestFailed), "", 0);
    TEST_ASSERT_EQUAL_STRING("RYR1", title(model));
}

void test_the_same_screen_keeps_its_scroll_position()
{
    DisplayModel model;
    model.onPoll(found("RYR1"), "", 1000);
    model.onPoll(found("RYR1"), "", 16000);
    TEST_ASSERT_EQUAL(15000, model.elapsedMs(16000));
}

void test_a_new_screen_restarts_scrolling()
{
    DisplayModel model;
    model.onPoll(found("RYR1"), "", 1000);
    model.onPoll(found("EZY2"), "", 16000);
    TEST_ASSERT_EQUAL(0, model.elapsedMs(16000));
}

void test_a_changing_altitude_updates_the_screen_without_restarting_scrolling()
{
    DisplayModel model;
    model.onPoll(found("RYR1"), "", 1000);
    PollResult climbed = found("RYR1");
    climbed.nearest->altitudeFt = 6000;

    model.onPoll(climbed, "", 16000);

    TEST_ASSERT_EQUAL_STRING("6000ft", model.screen().lines[3].text.c_str());
    TEST_ASSERT_EQUAL(15000, model.elapsedMs(16000));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_a_changing_altitude_updates_the_screen_without_restarting_scrolling);
    RUN_TEST(test_shows_the_found_flight);
    RUN_TEST(test_shows_the_idle_text_when_nothing_is_airborne);
    RUN_TEST(test_a_poll_that_is_not_due_changes_nothing);
    RUN_TEST(test_a_few_failures_keep_the_last_flight);
    RUN_TEST(test_repeated_failures_show_a_warning);
    RUN_TEST(test_a_success_resets_the_failure_count);
    RUN_TEST(test_the_same_screen_keeps_its_scroll_position);
    RUN_TEST(test_a_new_screen_restarts_scrolling);
    return UNITY_END();
}
