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

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_adsb_fi_url);
    RUN_TEST(test_adsb_lol_url);
    RUN_TEST(test_radius_is_capped_at_250);
    RUN_TEST(test_radius_is_at_least_1);
    return UNITY_END();
}
