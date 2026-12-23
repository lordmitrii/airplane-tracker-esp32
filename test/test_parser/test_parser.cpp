#include <unity.h>

#include "parser.h"

namespace
{
    const char* const SAMPLE = R"json({
      "ac": [
        {"hex": "347605", "flight": "AEA057  ", "t": "B789", "alt_baro": 17875, "lat": 40.43, "lon": -4.58},
        {"hex": "346419", "flight": "IBE0303 ", "t": "A359", "alt_baro": "ground", "lat": 40.49, "lon": -3.57},
        {"hex": "34628d", "t": "A359", "alt_baro": 5000, "lat": 40.50, "lon": -3.56},
        {"hex": "aaaaaa", "flight": "NOPOS   ", "t": "A320", "alt_baro": 9000},
        {"hex": "bbbbbb", "flight": "NOTYPE  ", "alt_baro": 12000, "lat": 41.0, "lon": -3.0}
      ],
      "total": 5
    })json";

    std::vector<Aircraft> parse(const std::string& json)
    {
        StringSource source(json);
        return parseAircraft(source).value_or(std::vector<Aircraft>{});
    }

    bool isRejected(const std::string& json)
    {
        StringSource source(json);
        return !parseAircraft(source).has_value();
    }
}  // namespace

void setUp() {}
void tearDown() {}

void test_trims_callsign_padding()
{
    const auto aircraft = parse(SAMPLE);
    TEST_ASSERT_EQUAL_STRING("AEA057", aircraft.at(0).callsign.c_str());
}

void test_reads_type_altitude_and_position()
{
    const auto plane = parse(SAMPLE).at(0);
    TEST_ASSERT_EQUAL_STRING("B789", plane.type.c_str());
    TEST_ASSERT_EQUAL(17875, plane.altitudeFt);
    TEST_ASSERT_FALSE(plane.onGround);
    TEST_ASSERT_FLOAT_WITHIN(0.0001, 40.43, plane.lat);
    TEST_ASSERT_FLOAT_WITHIN(0.0001, -4.58, plane.lon);
}

void test_marks_ground_altitude_as_on_ground()
{
    TEST_ASSERT_TRUE(parse(SAMPLE).at(1).onGround);
}

void test_missing_callsign_becomes_empty()
{
    TEST_ASSERT_EQUAL_STRING("", parse(SAMPLE).at(2).callsign.c_str());
}

void test_skips_planes_without_position()
{
    const auto aircraft = parse(SAMPLE);
    TEST_ASSERT_EQUAL(4, aircraft.size());
    for (const auto& plane : aircraft)
    {
        TEST_ASSERT_TRUE(plane.callsign != "NOPOS");
    }
}

void test_missing_type_becomes_empty()
{
    TEST_ASSERT_EQUAL_STRING("", parse(SAMPLE).at(3).type.c_str());
}

void test_reads_category_and_military_flag()
{
    const auto aircraft = parse(R"({"ac": [{"lat": 1.0, "lon": 2.0, "category": "A5", "dbFlags": 9},
                                          {"lat": 1.0, "lon": 2.0, "dbFlags": 8}]})");
    TEST_ASSERT_EQUAL_STRING("A5", aircraft.at(0).category.c_str());
    TEST_ASSERT_TRUE(aircraft.at(0).military);
    TEST_ASSERT_FALSE(aircraft.at(1).military);
}

void test_broken_data_is_rejected()
{
    TEST_ASSERT_TRUE(isRejected("not json"));
    TEST_ASSERT_TRUE(isRejected(""));
    TEST_ASSERT_TRUE(isRejected(R"({"total": 0})"));
}

void test_data_cut_short_is_rejected()
{
    TEST_ASSERT_TRUE(isRejected(std::string(SAMPLE).substr(0, 200)));
}

void test_an_empty_sky_is_not_an_error()
{
    TEST_ASSERT_FALSE(isRejected(R"({"ac": []})"));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_trims_callsign_padding);
    RUN_TEST(test_reads_type_altitude_and_position);
    RUN_TEST(test_marks_ground_altitude_as_on_ground);
    RUN_TEST(test_missing_callsign_becomes_empty);
    RUN_TEST(test_skips_planes_without_position);
    RUN_TEST(test_missing_type_becomes_empty);
    RUN_TEST(test_reads_category_and_military_flag);
    RUN_TEST(test_broken_data_is_rejected);
    RUN_TEST(test_data_cut_short_is_rejected);
    RUN_TEST(test_an_empty_sky_is_not_an_error);
    return UNITY_END();
}
