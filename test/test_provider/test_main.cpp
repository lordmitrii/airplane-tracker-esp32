#include <unity.h>

#include "provider.h"

void setUp() {}
void tearDown() {}

void test_adsb_fi_url()
{
    TEST_ASSERT_EQUAL_STRING(
        "https://opendata.adsb.fi/api/v3/lat/40.4168/lon/-3.7038/dist/50",
        buildNearbyUrl(Provider::AdsbFi, 40.4168, -3.7038, 50).c_str());
}

void test_adsb_lol_url()
{
    TEST_ASSERT_EQUAL_STRING(
        "https://api.adsb.lol/v2/point/40.4168/-3.7038/50",
        buildNearbyUrl(Provider::AdsbLol, 40.4168, -3.7038, 50).c_str());
}

void test_radius_is_capped_at_250()
{
    TEST_ASSERT_EQUAL_STRING(
        "https://opendata.adsb.fi/api/v3/lat/40.4168/lon/-3.7038/dist/250",
        buildNearbyUrl(Provider::AdsbFi, 40.4168, -3.7038, 999).c_str());
}

void test_radius_is_at_least_1()
{
    TEST_ASSERT_EQUAL_STRING(
        "https://api.adsb.lol/v2/point/40.4168/-3.7038/1",
        buildNearbyUrl(Provider::AdsbLol, 40.4168, -3.7038, 0).c_str());
}

void test_adsb_fi_polls_every_15_seconds()
{
    TEST_ASSERT_EQUAL(15, pollIntervalSeconds(Provider::AdsbFi));
}

void test_adsb_lol_stays_under_daily_limit()
{
    constexpr int SECONDS_PER_DAY = 24 * 60 * 60;
    constexpr int ADSB_LOL_DAILY_LIMIT = 500;
    TEST_ASSERT_TRUE(SECONDS_PER_DAY / pollIntervalSeconds(Provider::AdsbLol) <= ADSB_LOL_DAILY_LIMIT);
}

void test_provider_names()
{
    TEST_ASSERT_EQUAL_STRING("adsb.fi", providerName(Provider::AdsbFi));
    TEST_ASSERT_EQUAL_STRING("adsb.lol", providerName(Provider::AdsbLol));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_provider_names);
    RUN_TEST(test_adsb_fi_polls_every_15_seconds);
    RUN_TEST(test_adsb_lol_stays_under_daily_limit);
    RUN_TEST(test_adsb_fi_url);
    RUN_TEST(test_adsb_lol_url);
    RUN_TEST(test_radius_is_capped_at_250);
    RUN_TEST(test_radius_is_at_least_1);
    return UNITY_END();
}
