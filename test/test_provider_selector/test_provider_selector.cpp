#include <unity.h>

#include "provider_selector.h"

namespace
{
    constexpr int FAILURE_THRESHOLD = 3;
    constexpr uint32_t RETRY_PREFERRED_MS = 300000;

    ProviderSelector makeSelector()
    {
        return ProviderSelector({Provider::AdsbFi, Provider::AdsbLol}, FAILURE_THRESHOLD,
                                RETRY_PREFERRED_MS);
    }

    void failTimes(ProviderSelector& selector, int times, uint32_t nowMs)
    {
        for (int i = 0; i < times; ++i)
        {
            selector.recordFailure(nowMs);
        }
    }
}  // namespace

void setUp() {}
void tearDown() {}

void test_starts_with_the_preferred_provider()
{
    ProviderSelector selector = makeSelector();
    TEST_ASSERT_TRUE(selector.current(0) == Provider::AdsbFi);
}

void test_stays_on_the_preferred_provider_below_the_threshold()
{
    ProviderSelector selector = makeSelector();
    failTimes(selector, FAILURE_THRESHOLD - 1, 0);
    TEST_ASSERT_TRUE(selector.current(0) == Provider::AdsbFi);
}

void test_switches_to_the_fallback_at_the_threshold()
{
    ProviderSelector selector = makeSelector();
    failTimes(selector, FAILURE_THRESHOLD, 0);
    TEST_ASSERT_TRUE(selector.current(0) == Provider::AdsbLol);
}

void test_a_success_resets_the_failure_count()
{
    ProviderSelector selector = makeSelector();
    failTimes(selector, FAILURE_THRESHOLD - 1, 0);
    selector.recordSuccess();
    failTimes(selector, FAILURE_THRESHOLD - 1, 0);
    TEST_ASSERT_TRUE(selector.current(0) == Provider::AdsbFi);
}

void test_stays_on_the_fallback_until_the_retry_time()
{
    ProviderSelector selector = makeSelector();
    failTimes(selector, FAILURE_THRESHOLD, 1000);
    TEST_ASSERT_TRUE(selector.current(1000 + RETRY_PREFERRED_MS - 1) == Provider::AdsbLol);
}

void test_retries_the_preferred_provider_after_the_retry_time()
{
    ProviderSelector selector = makeSelector();
    failTimes(selector, FAILURE_THRESHOLD, 1000);
    TEST_ASSERT_TRUE(selector.current(1000 + RETRY_PREFERRED_MS) == Provider::AdsbFi);
}

void test_a_successful_retry_keeps_the_preferred_provider()
{
    ProviderSelector selector = makeSelector();
    failTimes(selector, FAILURE_THRESHOLD, 1000);
    const uint32_t retryAt = 1000 + RETRY_PREFERRED_MS;
    selector.current(retryAt);
    selector.recordSuccess();
    TEST_ASSERT_TRUE(selector.current(retryAt + 1000) == Provider::AdsbFi);
}

void test_a_single_failed_retry_returns_to_the_fallback()
{
    ProviderSelector selector = makeSelector();
    failTimes(selector, FAILURE_THRESHOLD, 1000);
    const uint32_t retryAt = 1000 + RETRY_PREFERRED_MS;
    selector.current(retryAt);
    selector.recordFailure(retryAt);
    TEST_ASSERT_TRUE(selector.current(retryAt) == Provider::AdsbLol);
}

void test_wraps_around_when_the_fallback_also_fails()
{
    ProviderSelector selector = makeSelector();
    failTimes(selector, FAILURE_THRESHOLD, 0);
    failTimes(selector, FAILURE_THRESHOLD, 0);
    TEST_ASSERT_TRUE(selector.current(0) == Provider::AdsbFi);
}

void test_an_empty_provider_list_falls_back_to_a_default()
{
    ProviderSelector selector({}, FAILURE_THRESHOLD, RETRY_PREFERRED_MS);
    TEST_ASSERT_TRUE(selector.current(0) == Provider::AdsbFi);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_starts_with_the_preferred_provider);
    RUN_TEST(test_stays_on_the_preferred_provider_below_the_threshold);
    RUN_TEST(test_switches_to_the_fallback_at_the_threshold);
    RUN_TEST(test_a_success_resets_the_failure_count);
    RUN_TEST(test_stays_on_the_fallback_until_the_retry_time);
    RUN_TEST(test_retries_the_preferred_provider_after_the_retry_time);
    RUN_TEST(test_a_successful_retry_keeps_the_preferred_provider);
    RUN_TEST(test_a_single_failed_retry_returns_to_the_fallback);
    RUN_TEST(test_wraps_around_when_the_fallback_also_fails);
    RUN_TEST(test_an_empty_provider_list_falls_back_to_a_default);
    return UNITY_END();
}
