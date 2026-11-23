#include <unity.h>

#include "route.h"

namespace
{
    const char* const KNOWN_ROUTE = R"json({"response":{"flightroute":{
      "callsign":"IBE303","callsign_icao":"IBE303","callsign_iata":"IB303",
      "airline":{"name":"Iberia Airlines","icao":"IBE","iata":"IB","country":"Spain"},
      "origin":{"country_name":"Spain","iata_code":"MAD","icao_code":"LEMD","municipality":"Madrid"},
      "destination":{"country_name":"Mexico","iata_code":"MEX","icao_code":"MMMX","municipality":"Mexico City"}
    }}})json";

    const char* const UNKNOWN_CALLSIGN = R"json({"response":"unknown callsign"})json";

    const char* const MISSING_DESTINATION = R"json({"response":{"flightroute":{
      "airline":{"name":"Iberia Airlines"},
      "origin":{"iata_code":"MAD"}
    }}})json";
}  // namespace

void setUp() {}
void tearDown() {}

void test_parses_known_route()
{
    const auto route = parseRoute(KNOWN_ROUTE);
    TEST_ASSERT_TRUE(route.has_value());
    TEST_ASSERT_EQUAL_STRING("Iberia Airlines", route->airline.c_str());
    TEST_ASSERT_EQUAL_STRING("MAD", route->originIata.c_str());
    TEST_ASSERT_EQUAL_STRING("MEX", route->destinationIata.c_str());
}

void test_unknown_callsign_returns_nothing()
{
    TEST_ASSERT_FALSE(parseRoute(UNKNOWN_CALLSIGN).has_value());
}

void test_missing_destination_returns_nothing()
{
    TEST_ASSERT_FALSE(parseRoute(MISSING_DESTINATION).has_value());
}

void test_invalid_json_returns_nothing()
{
    TEST_ASSERT_FALSE(parseRoute("not json").has_value());
}

void test_builds_route_url_from_callsign()
{
    TEST_ASSERT_EQUAL_STRING("https://api.adsbdb.com/v0/callsign/IBE303",
                             buildRouteUrl("IBE303").c_str());
}

void test_rejects_callsign_with_unsafe_characters()
{
    TEST_ASSERT_EQUAL_STRING("", buildRouteUrl("IBE/../x").c_str());
    TEST_ASSERT_EQUAL_STRING("", buildRouteUrl("AB C").c_str());
    TEST_ASSERT_EQUAL_STRING("", buildRouteUrl("A?b=1").c_str());
}

void test_rejects_empty_or_too_long_callsign()
{
    TEST_ASSERT_EQUAL_STRING("", buildRouteUrl("").c_str());
    TEST_ASSERT_EQUAL_STRING("", buildRouteUrl("ABCDEFGHI").c_str());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_builds_route_url_from_callsign);
    RUN_TEST(test_rejects_callsign_with_unsafe_characters);
    RUN_TEST(test_rejects_empty_or_too_long_callsign);
    RUN_TEST(test_parses_known_route);
    RUN_TEST(test_unknown_callsign_returns_nothing);
    RUN_TEST(test_missing_destination_returns_nothing);
    RUN_TEST(test_invalid_json_returns_nothing);
    return UNITY_END();
}
