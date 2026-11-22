#include <unity.h>

#include <vector>

#include "aircraft.h"
#include "nearest.h"

namespace {

constexpr double HOME_LAT = 40.0;
constexpr double HOME_LON = -3.0;

Aircraft makeAircraft(const char* callsign, double lat, double lon, bool onGround = false) {
    return Aircraft{callsign, "A320", 30000, onGround, lat, lon};
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_empty_list_returns_nothing() {
    const auto result = findNearestAirborne({}, HOME_LAT, HOME_LON);
    TEST_ASSERT_FALSE(result.has_value());
}

void test_picks_the_closest_aircraft() {
    const std::vector<Aircraft> aircraft = {
        makeAircraft("FAR", 41.0, -3.0),
        makeAircraft("NEAR", 40.1, -3.0),
        makeAircraft("MID", 40.5, -3.0),
    };
    const auto result = findNearestAirborne(aircraft, HOME_LAT, HOME_LON);
    TEST_ASSERT_TRUE(result.has_value());
    TEST_ASSERT_EQUAL_STRING("NEAR", result->callsign.c_str());
}

void test_ignores_aircraft_on_the_ground() {
    const std::vector<Aircraft> aircraft = {
        makeAircraft("TAXI", 40.0, -3.0, true),
        makeAircraft("AIRBORNE", 41.0, -3.0),
    };
    const auto result = findNearestAirborne(aircraft, HOME_LAT, HOME_LON);
    TEST_ASSERT_TRUE(result.has_value());
    TEST_ASSERT_EQUAL_STRING("AIRBORNE", result->callsign.c_str());
}

void test_only_grounded_aircraft_returns_nothing() {
    const std::vector<Aircraft> aircraft = {makeAircraft("TAXI", 40.0, -3.0, true)};
    TEST_ASSERT_FALSE(findNearestAirborne(aircraft, HOME_LAT, HOME_LON).has_value());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_empty_list_returns_nothing);
    RUN_TEST(test_picks_the_closest_aircraft);
    RUN_TEST(test_ignores_aircraft_on_the_ground);
    RUN_TEST(test_only_grounded_aircraft_returns_nothing);
    return UNITY_END();
}
