#include <unity.h>

#include <string>

#include "aircraft_name.h"
#include "flight_screen.h"

namespace
{
    const Aircraft EASYJET{"EZY94KA", "A20N", 16225, false, 0.0, 0.0, "AIRBUS A-320neo", -900};
    const Route BIRMINGHAM_LISBON{"easyJet", "BHX", "LIS"};

    const char* text(const Screen& screen, int line)
    {
        return screen.lines[line].text.c_str();
    }

    ScreenLine normalLineOf(const std::string& content, int x = 0)
    {
        return {x, 0, TextSize::Normal, content, Tone::Primary};
    }
}  // namespace

void setUp() {}
void tearDown() {}

void test_flight_screen_shows_airline_model_route_and_altitude()
{
    const Screen screen = flightScreen(EASYJET, BIRMINGHAM_LISBON);

    TEST_ASSERT_EQUAL_STRING("easyJet", text(screen, 0));
    TEST_ASSERT_EQUAL_STRING("A320neo", text(screen, 1));
    TEST_ASSERT_EQUAL_STRING("BHX>LIS", text(screen, 2));
    TEST_ASSERT_EQUAL_STRING("16225ft", text(screen, 3));
    TEST_ASSERT_EQUAL_STRING("U2", screen.badge->code.c_str());
    TEST_ASSERT_TRUE(*screen.trend == Trend::Descending);
}

void test_route_and_altitude_share_the_bottom_bar()
{
    const Screen screen = flightScreen(EASYJET, BIRMINGHAM_LISBON);
    const ScreenLine& route = screen.lines[2];
    const ScreenLine& altitude = screen.lines[3];

    TEST_ASSERT_EQUAL(route.y, altitude.y);
    TEST_ASSERT_EQUAL(SCREEN_WIDTH_PX - SCREEN_PADDING_PX,
                      altitude.x + textWidth(altitude.text, altitude.size));
    TEST_ASSERT_TRUE(route.x + textWidth(route.text, route.size) < altitude.x - TREND_SIZE_PX);
}

void test_the_flight_screen_keeps_one_pixel_of_padding()
{
    const Screen screen = flightScreen(EASYJET, BIRMINGHAM_LISBON);

    TEST_ASSERT_EQUAL(1, screen.lines[0].y);
    TEST_ASSERT_EQUAL(18, screen.lines[0].x);
    TEST_ASSERT_EQUAL(1, screen.lines[2].x);
    TEST_ASSERT_EQUAL(32 - 1, screen.lines[2].y + 5);
}

void test_a_long_callsign_drops_the_unit_to_make_room()
{
    const Screen screen =
        flightScreen({"EZY123AB", "A320", 41000, false, 0.0, 0.0, "", 0}, std::nullopt);

    TEST_ASSERT_EQUAL_STRING("41000", text(screen, 3));
}

void test_without_a_route_the_callsign_takes_its_place()
{
    const Screen screen = flightScreen(EASYJET, std::nullopt);

    TEST_ASSERT_EQUAL_STRING("easyJet", text(screen, 0));
    TEST_ASSERT_EQUAL_STRING("EZY94KA", text(screen, 2));
}

void test_a_registration_is_treated_as_private()
{
    const Screen screen = flightScreen({"N66ZG", "GLF6", 5400, false, 0.0, 0.0, "", 0}, std::nullopt);

    TEST_ASSERT_EQUAL_STRING("Private", text(screen, 0));
    TEST_ASSERT_EQUAL_STRING("G650", text(screen, 1));
    TEST_ASSERT_EQUAL_STRING("PVT", screen.badge->code.c_str());
}

void test_an_unlisted_airline_shows_its_prefix_and_callsign()
{
    const Screen screen = flightScreen({"XYZ123", "A320", 1000, false, 0.0, 0.0, "", 0}, std::nullopt);

    TEST_ASSERT_EQUAL_STRING("XYZ123", text(screen, 0));
    TEST_ASSERT_EQUAL_STRING("XYZ", screen.badge->code.c_str());
}

void test_an_unlisted_type_keeps_its_code()
{
    TEST_ASSERT_EQUAL_STRING("A350-900", aircraftName("A359").c_str());
    TEST_ASSERT_EQUAL_STRING("737-800", aircraftName("B738").c_str());
    TEST_ASSERT_EQUAL_STRING("ZZ99", aircraftName("ZZ99").c_str());
}

void test_trend_ignores_small_vertical_rates()
{
    TEST_ASSERT_TRUE(trendFor(1800) == Trend::Climbing);
    TEST_ASSERT_TRUE(trendFor(-1800) == Trend::Descending);
    TEST_ASSERT_TRUE(trendFor(64) == Trend::Level);
    TEST_ASSERT_TRUE(trendFor(-64) == Trend::Level);
    TEST_ASSERT_TRUE(trendFor(0) == Trend::Level);
}

void test_idle_screen_uses_the_text_or_a_fallback()
{
    TEST_ASSERT_EQUAL_STRING("Hello", text(idleScreen("Hello"), 1));
    TEST_ASSERT_EQUAL_STRING("NO PLANES", text(idleScreen(""), 1));
    TEST_ASSERT_FALSE(idleScreen("").badge.has_value());
}

void test_setup_screen_splits_a_long_network_name_at_a_space()
{
    const Screen screen = setupScreen("You are 30 LOL");

    TEST_ASSERT_EQUAL_STRING("You are 30", text(screen, 1));
    TEST_ASSERT_EQUAL_STRING("LOL", text(screen, 2));
}

void test_setup_screen_splits_a_name_without_spaces()
{
    const Screen screen = setupScreen("FlightDisplay");

    TEST_ASSERT_EQUAL_STRING("FlightDisp", text(screen, 1));
    TEST_ASSERT_EQUAL_STRING("lay", text(screen, 2));
}

void test_accented_letters_become_plain_ones()
{
    TEST_ASSERT_EQUAL_STRING("Aeromexico", toDisplayText("Aerom\xC3\xA9xico").c_str());
    TEST_ASSERT_EQUAL_STRING("Espana", toDisplayText("Espa\xC3\xB1" "a").c_str());
}

void test_other_characters_are_dropped()
{
    TEST_ASSERT_EQUAL_STRING("ab", toDisplayText("a\xE2\x9C\x88" "b").c_str());
}

void test_text_beside_the_badge_scrolls_sooner()
{
    TEST_ASSERT_EQUAL(0, scrollOffset(normalLineOf("12345678"), 100000));
    TEST_ASSERT_TRUE(textWidth("12345678", TextSize::Normal) > SCREEN_WIDTH_PX - 19);
    TEST_ASSERT_TRUE(scrollOffset(normalLineOf("12345678", 19), 2000) > 0);
}

void test_long_text_waits_scrolls_to_its_end_and_starts_over()
{
    const ScreenLine line = normalLineOf("123456789012345");
    const int overflow = textWidth(line.text, line.size) - (SCREEN_WIDTH_PX - SCREEN_PADDING_PX);
    const uint32_t cycle = 1500 + overflow * 70 + 1500;

    TEST_ASSERT_EQUAL(0, scrollOffset(line, 0));
    TEST_ASSERT_EQUAL(0, scrollOffset(line, 1499));
    TEST_ASSERT_EQUAL(1, scrollOffset(line, 1500 + 70));
    TEST_ASSERT_EQUAL(overflow, scrollOffset(line, 1500 + overflow * 70));
    TEST_ASSERT_EQUAL(0, scrollOffset(line, cycle));
}

void test_a_moved_route_does_not_shorten_the_altitude() {
    Layout layout;
    layout.routeY = 14;
    Aircraft aircraft{};
    aircraft.altitudeFt = 16225;

    const Screen screen = flightScreen(aircraft, Route{"", "LHR", "JFK"}, layout);

    TEST_ASSERT_EQUAL_INT(14, screen.lines[2].y);
    TEST_ASSERT_EQUAL_STRING("16225ft", screen.lines[3].text.c_str());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_flight_screen_shows_airline_model_route_and_altitude);
    RUN_TEST(test_route_and_altitude_share_the_bottom_bar);
    RUN_TEST(test_the_flight_screen_keeps_one_pixel_of_padding);
    RUN_TEST(test_a_long_callsign_drops_the_unit_to_make_room);
    RUN_TEST(test_without_a_route_the_callsign_takes_its_place);
    RUN_TEST(test_a_registration_is_treated_as_private);
    RUN_TEST(test_an_unlisted_airline_shows_its_prefix_and_callsign);
    RUN_TEST(test_an_unlisted_type_keeps_its_code);
    RUN_TEST(test_trend_ignores_small_vertical_rates);
    RUN_TEST(test_idle_screen_uses_the_text_or_a_fallback);
    RUN_TEST(test_setup_screen_splits_a_long_network_name_at_a_space);
    RUN_TEST(test_setup_screen_splits_a_name_without_spaces);
    RUN_TEST(test_accented_letters_become_plain_ones);
    RUN_TEST(test_other_characters_are_dropped);
    RUN_TEST(test_text_beside_the_badge_scrolls_sooner);
    RUN_TEST(test_long_text_waits_scrolls_to_its_end_and_starts_over);
    RUN_TEST(test_a_moved_route_does_not_shorten_the_altitude);
    return UNITY_END();
}
