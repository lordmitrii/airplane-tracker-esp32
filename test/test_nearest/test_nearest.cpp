#include <unity.h>

#include <string>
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
    const auto result = pickAircraft({}, HOME_LAT, HOME_LON);
    TEST_ASSERT_FALSE(result.has_value());
}

void test_picks_the_closest_aircraft() {
    const std::vector<Aircraft> aircraft = {
        makeAircraft("FAR", 41.0, -3.0),
        makeAircraft("NEAR", 40.1, -3.0),
        makeAircraft("MID", 40.5, -3.0),
    };
    const auto result = pickAircraft(aircraft, HOME_LAT, HOME_LON);
    TEST_ASSERT_TRUE(result.has_value());
    TEST_ASSERT_EQUAL_STRING("NEAR", result->callsign.c_str());
}

void test_ignores_aircraft_on_the_ground() {
    const std::vector<Aircraft> aircraft = {
        makeAircraft("TAXI", 40.0, -3.0, true),
        makeAircraft("AIRBORNE", 41.0, -3.0),
    };
    const auto result = pickAircraft(aircraft, HOME_LAT, HOME_LON);
    TEST_ASSERT_TRUE(result.has_value());
    TEST_ASSERT_EQUAL_STRING("AIRBORNE", result->callsign.c_str());
}

void test_only_grounded_aircraft_returns_nothing() {
    const std::vector<Aircraft> aircraft = {makeAircraft("TAXI", 40.0, -3.0, true)};
    TEST_ASSERT_FALSE(pickAircraft(aircraft, HOME_LAT, HOME_LON).has_value());
}

Aircraft makeFlight(const char* callsign, const char* type, double lat, bool military = false) {
    return Aircraft{callsign, type, 30000, false, lat, -3.0, "", 0, "", military};
}

const char* picked(const std::vector<Aircraft>& aircraft) {
    static std::string callsign;
    callsign = pickAircraft(aircraft, HOME_LAT, HOME_LON)->callsign;
    return callsign.c_str();
}

void test_prefers_a_passenger_flight_over_nearer_private_and_cargo_ones() {
    TEST_ASSERT_EQUAL_STRING("BAW12", picked({makeFlight("GABCD", "C172", 40.1),
                                              makeFlight("FDX5", "B77L", 40.2),
                                              makeFlight("BAW12", "A320", 40.5)}));
}

void test_prefers_a_rare_aircraft_over_a_nearer_passenger_flight() {
    TEST_ASSERT_EQUAL_STRING("UAE7", picked({makeFlight("BAW12", "A320", 40.1),
                                             makeFlight("UAE7", "A388", 40.5)}));
    TEST_ASSERT_EQUAL_STRING("RRR1", picked({makeFlight("BAW12", "A320", 40.1),
                                             makeFlight("RRR1", "A400", 40.5, true)}));
}

void test_shows_the_nearest_of_the_rest_when_there_is_nothing_better() {
    TEST_ASSERT_EQUAL_STRING("FDX5", picked({makeFlight("GABCD", "C172", 40.5),
                                             makeFlight("FDX5", "B77L", 40.2)}));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_prefers_a_passenger_flight_over_nearer_private_and_cargo_ones);
    RUN_TEST(test_prefers_a_rare_aircraft_over_a_nearer_passenger_flight);
    RUN_TEST(test_shows_the_nearest_of_the_rest_when_there_is_nothing_better);
    RUN_TEST(test_empty_list_returns_nothing);
    RUN_TEST(test_picks_the_closest_aircraft);
    RUN_TEST(test_ignores_aircraft_on_the_ground);
    RUN_TEST(test_only_grounded_aircraft_returns_nothing);
    return UNITY_END();
}
