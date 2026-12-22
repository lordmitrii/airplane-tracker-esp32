#include <unity.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "flight_tracker.h"

namespace
{
    class FakeHttp : public HttpGetter
    {
    public:
        HttpResponse get(const std::string& url) override
        {
            requests.push_back(url);
            const auto found = responses.find(url);
            return found != responses.end() ? found->second : HttpResponse{HTTP_STATUS_NOT_FOUND, ""};
        }

        int requestCount(const std::string& url) const
        {
            return static_cast<int>(std::count(requests.begin(), requests.end(), url));
        }

        std::map<std::string, HttpResponse> responses;
        std::vector<std::string> requests;
    };

    class FakeClock : public Clock
    {
    public:
        uint32_t nowMs() const override
        {
            return now;
        }

        uint32_t now = 0;
    };

    constexpr double HOME_LAT = 40.0;
    constexpr double HOME_LON = -3.0;
    constexpr int RADIUS_NM = 50;
    constexpr uint32_t POLL_INTERVAL_MS = 15000;
    constexpr uint32_t UNKNOWN_ROUTE_RETRY_MS = 11 * 60 * 1000;

    constexpr uint32_t FALLBACK_POLL_INTERVAL_MS = 180000;
    constexpr uint32_t PREFERRED_RETRY_MS = 5 * 60 * 1000;

    const TrackerConfig CONFIG{HOME_LAT, HOME_LON, RADIUS_NM, {Provider::AdsbFi}};
    const TrackerConfig CONFIG_WITH_FALLBACK{
        HOME_LAT, HOME_LON, RADIUS_NM, {Provider::AdsbFi, Provider::AdsbLol}};
    const std::string NEARBY_URL = buildNearbyUrl(Provider::AdsbFi, HOME_LAT, HOME_LON, RADIUS_NM);
    const std::string FALLBACK_URL = buildNearbyUrl(Provider::AdsbLol, HOME_LAT, HOME_LON, RADIUS_NM);
    const std::string ROUTE_URL = buildRouteUrl("IBE303");

    const char* const AIRBORNE_AIRCRAFT = R"json({"ac":[
      {"flight":"IBE303  ","t":"A359","alt_baro":30000,"lat":40.1,"lon":-3.0}
    ]})json";

    const char* const GROUNDED_AIRCRAFT = R"json({"ac":[
      {"flight":"IBE303  ","t":"A359","alt_baro":"ground","lat":40.1,"lon":-3.0}
    ]})json";

    const char* const AIRCRAFT_WITHOUT_CALLSIGN = R"json({"ac":[
      {"t":"A359","alt_baro":30000,"lat":40.1,"lon":-3.0}
    ]})json";

    const char* const KNOWN_ROUTE = R"json({"response":{"flightroute":{
      "airline":{"name":"Iberia Airlines"},
      "origin":{"iata_code":"MAD"},
      "destination":{"iata_code":"MEX"}
    }}})json";

    const char* const UNKNOWN_ROUTE = R"json({"response":"unknown callsign"})json";

    FakeHttp http;
    FakeClock systemClock;
}  // namespace

void setUp()
{
    http = FakeHttp();
    systemClock = FakeClock();
}

void tearDown() {}

void test_first_update_polls_immediately()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    FlightTracker tracker(CONFIG, http, systemClock);

    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.status == PollStatus::Found);
    TEST_ASSERT_EQUAL(1, result.aircraftCount);
    TEST_ASSERT_EQUAL_STRING("IBE303", result.nearest->callsign.c_str());
}

void test_does_not_poll_again_within_the_interval()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    FlightTracker tracker(CONFIG, http, systemClock);
    tracker.update();

    systemClock.now = POLL_INTERVAL_MS - 1;
    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.status == PollStatus::NotDue);
    TEST_ASSERT_EQUAL(1, http.requestCount(NEARBY_URL));
}

void test_polls_again_once_the_interval_has_passed()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    FlightTracker tracker(CONFIG, http, systemClock);
    tracker.update();

    systemClock.now = POLL_INTERVAL_MS;
    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.status == PollStatus::Found);
    TEST_ASSERT_EQUAL(2, http.requestCount(NEARBY_URL));
}

void test_failed_aircraft_request_is_reported()
{
    http.responses[NEARBY_URL] = {500, ""};
    FlightTracker tracker(CONFIG, http, systemClock);

    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.status == PollStatus::RequestFailed);
    TEST_ASSERT_EQUAL(500, result.httpStatus);
}

void test_reports_nothing_airborne()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, GROUNDED_AIRCRAFT};
    FlightTracker tracker(CONFIG, http, systemClock);

    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.status == PollStatus::NothingAirborne);
    TEST_ASSERT_EQUAL(1, result.aircraftCount);
    TEST_ASSERT_FALSE(result.nearest.has_value());
}

void test_attaches_the_route_when_known()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    http.responses[ROUTE_URL] = {HTTP_STATUS_OK, KNOWN_ROUTE};
    FlightTracker tracker(CONFIG, http, systemClock);

    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.route.has_value());
    TEST_ASSERT_EQUAL_STRING("MAD", result.route->originIata.c_str());
    TEST_ASSERT_EQUAL_STRING("MEX", result.route->destinationIata.c_str());
}

void test_known_route_is_requested_only_once()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    http.responses[ROUTE_URL] = {HTTP_STATUS_OK, KNOWN_ROUTE};
    FlightTracker tracker(CONFIG, http, systemClock);

    tracker.update();
    systemClock.now = POLL_INTERVAL_MS;
    const PollResult second = tracker.update();

    TEST_ASSERT_TRUE(second.route.has_value());
    TEST_ASSERT_EQUAL(1, http.requestCount(ROUTE_URL));
}

void test_unknown_route_is_remembered()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    http.responses[ROUTE_URL] = {HTTP_STATUS_NOT_FOUND, UNKNOWN_ROUTE};
    FlightTracker tracker(CONFIG, http, systemClock);

    tracker.update();
    systemClock.now = POLL_INTERVAL_MS;
    const PollResult second = tracker.update();

    TEST_ASSERT_FALSE(second.route.has_value());
    TEST_ASSERT_EQUAL(1, http.requestCount(ROUTE_URL));
}

void test_unknown_route_is_asked_again_after_it_expires()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    http.responses[ROUTE_URL] = {HTTP_STATUS_NOT_FOUND, UNKNOWN_ROUTE};
    FlightTracker tracker(CONFIG, http, systemClock);

    tracker.update();
    systemClock.now = UNKNOWN_ROUTE_RETRY_MS;
    tracker.update();

    TEST_ASSERT_EQUAL(2, http.requestCount(ROUTE_URL));
}

void test_network_error_on_route_is_not_remembered()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    http.responses[ROUTE_URL] = {-1, ""};
    FlightTracker tracker(CONFIG, http, systemClock);

    tracker.update();
    systemClock.now = POLL_INTERVAL_MS;
    tracker.update();

    TEST_ASSERT_EQUAL(2, http.requestCount(ROUTE_URL));
}

void test_skips_route_lookup_without_a_callsign()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRCRAFT_WITHOUT_CALLSIGN};
    FlightTracker tracker(CONFIG, http, systemClock);

    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.status == PollStatus::Found);
    TEST_ASSERT_FALSE(result.route.has_value());
    TEST_ASSERT_EQUAL(1, static_cast<int>(http.requests.size()));
}

void failPreferredProviderThreeTimes(FlightTracker& tracker)
{
    for (uint32_t i = 0; i < 3; ++i)
    {
        systemClock.now = i * POLL_INTERVAL_MS;
        tracker.update();
    }
}

void test_switches_to_the_fallback_provider_after_repeated_failures()
{
    http.responses[NEARBY_URL] = {500, ""};
    http.responses[FALLBACK_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    FlightTracker tracker(CONFIG_WITH_FALLBACK, http, systemClock);
    failPreferredProviderThreeTimes(tracker);

    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.status == PollStatus::Found);
    TEST_ASSERT_TRUE(result.provider == Provider::AdsbLol);
    TEST_ASSERT_EQUAL(3, http.requestCount(NEARBY_URL));
}

void test_fallback_provider_is_polled_at_its_own_interval()
{
    http.responses[NEARBY_URL] = {500, ""};
    http.responses[FALLBACK_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    FlightTracker tracker(CONFIG_WITH_FALLBACK, http, systemClock);
    failPreferredProviderThreeTimes(tracker);
    const uint32_t switchedAt = systemClock.now;
    tracker.update();

    systemClock.now = switchedAt + POLL_INTERVAL_MS;
    const PollResult tooSoon = tracker.update();
    systemClock.now = switchedAt + FALLBACK_POLL_INTERVAL_MS;
    const PollResult onTime = tracker.update();

    TEST_ASSERT_TRUE(tooSoon.status == PollStatus::NotDue);
    TEST_ASSERT_TRUE(onTime.status == PollStatus::Found);
    TEST_ASSERT_EQUAL(2, http.requestCount(FALLBACK_URL));
}

void test_returns_to_the_preferred_provider_when_it_recovers()
{
    http.responses[NEARBY_URL] = {500, ""};
    http.responses[FALLBACK_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    FlightTracker tracker(CONFIG_WITH_FALLBACK, http, systemClock);
    failPreferredProviderThreeTimes(tracker);
    const uint32_t switchedAt = systemClock.now;
    tracker.update();

    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    systemClock.now = switchedAt + PREFERRED_RETRY_MS;
    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.status == PollStatus::Found);
    TEST_ASSERT_TRUE(result.provider == Provider::AdsbFi);
}

void test_failed_retry_goes_straight_back_to_the_fallback()
{
    http.responses[NEARBY_URL] = {500, ""};
    http.responses[FALLBACK_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    FlightTracker tracker(CONFIG_WITH_FALLBACK, http, systemClock);
    failPreferredProviderThreeTimes(tracker);
    const uint32_t switchedAt = systemClock.now;
    tracker.update();

    systemClock.now = switchedAt + PREFERRED_RETRY_MS;
    const PollResult failedRetry = tracker.update();
    systemClock.now += 100;
    const PollResult afterwards = tracker.update();

    TEST_ASSERT_TRUE(failedRetry.status == PollStatus::RequestFailed);
    TEST_ASSERT_TRUE(failedRetry.provider == Provider::AdsbFi);
    TEST_ASSERT_TRUE(afterwards.status == PollStatus::Found);
    TEST_ASSERT_TRUE(afterwards.provider == Provider::AdsbLol);
}

void test_asks_the_fallback_when_the_route_database_has_nothing()
{
    const std::string fallbackUrl = buildFallbackRouteUrl("IBE303");
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    http.responses[ROUTE_URL] = {HTTP_STATUS_NOT_FOUND, UNKNOWN_ROUTE};
    http.responses[fallbackUrl] = {HTTP_STATUS_OK, R"({"_airport_codes_iata":"MAD-BOG"})"};
    FlightTracker tracker(CONFIG, http, systemClock);

    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.route.has_value());
    TEST_ASSERT_EQUAL_STRING("BOG", result.route->destinationIata.c_str());
}

void test_does_not_ask_the_fallback_when_the_route_is_found()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    http.responses[ROUTE_URL] = {HTTP_STATUS_OK, KNOWN_ROUTE};
    FlightTracker tracker(CONFIG, http, systemClock);

    tracker.update();

    TEST_ASSERT_EQUAL(0, http.requestCount(buildFallbackRouteUrl("IBE303")));
}

void test_network_error_on_the_fallback_is_not_remembered()
{
    const std::string fallbackUrl = buildFallbackRouteUrl("IBE303");
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, AIRBORNE_AIRCRAFT};
    http.responses[ROUTE_URL] = {HTTP_STATUS_NOT_FOUND, UNKNOWN_ROUTE};
    http.responses[fallbackUrl] = {-1, ""};
    FlightTracker tracker(CONFIG, http, systemClock);

    tracker.update();
    systemClock.now = POLL_INTERVAL_MS;
    tracker.update();

    TEST_ASSERT_EQUAL(2, http.requestCount(fallbackUrl));
}

void test_data_cut_short_is_a_failure_and_not_an_empty_sky()
{
    http.responses[NEARBY_URL] = {HTTP_STATUS_OK, R"({"ac":[{"flight":"IBE3)"};
    FlightTracker tracker(CONFIG, http, systemClock);

    const PollResult result = tracker.update();

    TEST_ASSERT_TRUE(result.status == PollStatus::RequestFailed);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_data_cut_short_is_a_failure_and_not_an_empty_sky);
    RUN_TEST(test_asks_the_fallback_when_the_route_database_has_nothing);
    RUN_TEST(test_does_not_ask_the_fallback_when_the_route_is_found);
    RUN_TEST(test_network_error_on_the_fallback_is_not_remembered);
    RUN_TEST(test_switches_to_the_fallback_provider_after_repeated_failures);
    RUN_TEST(test_fallback_provider_is_polled_at_its_own_interval);
    RUN_TEST(test_returns_to_the_preferred_provider_when_it_recovers);
    RUN_TEST(test_failed_retry_goes_straight_back_to_the_fallback);
    RUN_TEST(test_first_update_polls_immediately);
    RUN_TEST(test_does_not_poll_again_within_the_interval);
    RUN_TEST(test_polls_again_once_the_interval_has_passed);
    RUN_TEST(test_failed_aircraft_request_is_reported);
    RUN_TEST(test_reports_nothing_airborne);
    RUN_TEST(test_attaches_the_route_when_known);
    RUN_TEST(test_known_route_is_requested_only_once);
    RUN_TEST(test_unknown_route_is_remembered);
    RUN_TEST(test_unknown_route_is_asked_again_after_it_expires);
    RUN_TEST(test_network_error_on_route_is_not_remembered);
    RUN_TEST(test_skips_route_lookup_without_a_callsign);
    return UNITY_END();
}
