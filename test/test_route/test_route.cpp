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

void test_builds_the_fallback_route_url()
{
    TEST_ASSERT_EQUAL_STRING("https://vrs-standing-data.adsb.lol/routes/WU/WUK373.json",
                             buildFallbackRouteUrl("WUK373").c_str());
}

void test_fallback_url_rejects_unsafe_callsigns()
{
    TEST_ASSERT_EQUAL_STRING("", buildFallbackRouteUrl("../etc").c_str());
    TEST_ASSERT_EQUAL_STRING("", buildFallbackRouteUrl("A").c_str());
    TEST_ASSERT_EQUAL_STRING("", buildFallbackRouteUrl("").c_str());
}

void test_parses_the_fallback_route()
{
    const auto route = parseFallbackRoute(
        R"({"callsign":"WUK373","airport_codes":"UDYZ-EGGW","_airport_codes_iata":"EVN-LTN"})");

    TEST_ASSERT_TRUE(route.has_value());
    TEST_ASSERT_EQUAL_STRING("EVN", route->originIata.c_str());
    TEST_ASSERT_EQUAL_STRING("LTN", route->destinationIata.c_str());
    TEST_ASSERT_EQUAL_STRING("", route->airline.c_str());
}

void test_fallback_route_with_stops_uses_first_and_last()
{
    const auto route = parseFallbackRoute(R"({"_airport_codes_iata":"LTN-AGP-FAO"})");

    TEST_ASSERT_EQUAL_STRING("LTN", route->originIata.c_str());
    TEST_ASSERT_EQUAL_STRING("FAO", route->destinationIata.c_str());
}

void test_fallback_route_rejects_unusable_answers()
{
    TEST_ASSERT_FALSE(parseFallbackRoute(R"({"_airport_codes_iata":"unknown"})").has_value());
    TEST_ASSERT_FALSE(parseFallbackRoute(R"({"_airport_codes_iata":"EGGW-EVN"})").has_value());
    TEST_ASSERT_FALSE(parseFallbackRoute(R"({"_airport_codes_iata":"EVN-"})").has_value());
    TEST_ASSERT_FALSE(parseFallbackRoute("{}").has_value());
    TEST_ASSERT_FALSE(parseFallbackRoute("<!DOCTYPE html>").has_value());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_builds_the_fallback_route_url);
    RUN_TEST(test_fallback_url_rejects_unsafe_callsigns);
    RUN_TEST(test_parses_the_fallback_route);
    RUN_TEST(test_fallback_route_with_stops_uses_first_and_last);
    RUN_TEST(test_fallback_route_rejects_unusable_answers);
    RUN_TEST(test_builds_route_url_from_callsign);
    RUN_TEST(test_rejects_callsign_with_unsafe_characters);
    RUN_TEST(test_rejects_empty_or_too_long_callsign);
    RUN_TEST(test_parses_known_route);
    RUN_TEST(test_unknown_callsign_returns_nothing);
    RUN_TEST(test_missing_destination_returns_nothing);
    RUN_TEST(test_invalid_json_returns_nothing);
    return UNITY_END();
}
