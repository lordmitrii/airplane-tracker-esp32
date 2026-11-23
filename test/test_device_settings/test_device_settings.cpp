#include <unity.h>

#include <cmath>

#include "device_settings.h"

void setUp() {}
void tearDown() {}

void test_parses_valid_input()
{
    const auto settings = parseSettings("51.9961", "-0.7338", "50");

    TEST_ASSERT_TRUE(settings.has_value());
    TEST_ASSERT_FLOAT_WITHIN(0.00001, 51.9961, settings->lat);
    TEST_ASSERT_FLOAT_WITHIN(0.00001, -0.7338, settings->lon);
    TEST_ASSERT_EQUAL(50, settings->radiusNm);
}

void test_accepts_a_comma_as_decimal_separator()
{
    const auto settings = parseSettings("51,9961", "-0,7338", "50");

    TEST_ASSERT_TRUE(settings.has_value());
    TEST_ASSERT_FLOAT_WITHIN(0.00001, 51.9961, settings->lat);
    TEST_ASSERT_FLOAT_WITHIN(0.00001, -0.7338, settings->lon);
}

void test_ignores_surrounding_whitespace()
{
    TEST_ASSERT_TRUE(parseSettings("  51.9961 ", "\t-0.7338\n", " 50 ").has_value());
}

void test_accepts_the_range_limits()
{
    TEST_ASSERT_TRUE(parseSettings("90", "180", "250").has_value());
    TEST_ASSERT_TRUE(parseSettings("-90", "-180", "1").has_value());
}

void test_rejects_latitude_out_of_range()
{
    TEST_ASSERT_FALSE(parseSettings("90.1", "0", "50").has_value());
    TEST_ASSERT_FALSE(parseSettings("-90.1", "0", "50").has_value());
}

void test_rejects_longitude_out_of_range()
{
    TEST_ASSERT_FALSE(parseSettings("0", "180.1", "50").has_value());
    TEST_ASSERT_FALSE(parseSettings("0", "-180.1", "50").has_value());
}

void test_rejects_radius_out_of_range()
{
    TEST_ASSERT_FALSE(parseSettings("0", "0", "0").has_value());
    TEST_ASSERT_FALSE(parseSettings("0", "0", "251").has_value());
    TEST_ASSERT_FALSE(parseSettings("0", "0", "-5").has_value());
}

void test_rejects_empty_fields()
{
    TEST_ASSERT_FALSE(parseSettings("", "0", "50").has_value());
    TEST_ASSERT_FALSE(parseSettings("0", "  ", "50").has_value());
    TEST_ASSERT_FALSE(parseSettings("0", "0", "").has_value());
}

void test_rejects_text()
{
    TEST_ASSERT_FALSE(parseSettings("north", "0", "50").has_value());
    TEST_ASSERT_FALSE(parseSettings("51.9abc", "0", "50").has_value());
    TEST_ASSERT_FALSE(parseSettings("0", "0", "fifty").has_value());
}

void test_rejects_special_number_formats()
{
    TEST_ASSERT_FALSE(parseSettings("nan", "0", "50").has_value());
    TEST_ASSERT_FALSE(parseSettings("0", "inf", "50").has_value());
    TEST_ASSERT_FALSE(parseSettings("0x10", "0", "50").has_value());
    TEST_ASSERT_FALSE(parseSettings("1e1", "0", "50").has_value());
}

void test_rejects_a_fractional_radius()
{
    TEST_ASSERT_FALSE(parseSettings("0", "0", "50.5").has_value());
}

void test_rejects_a_radius_too_large_for_an_int()
{
    TEST_ASSERT_FALSE(parseSettings("0", "0", "99999999999").has_value());
}

void test_is_valid_rejects_not_a_number()
{
    const Settings settings{std::nan(""), 0.0, 50};
    TEST_ASSERT_FALSE(isValid(settings));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_parses_valid_input);
    RUN_TEST(test_accepts_a_comma_as_decimal_separator);
    RUN_TEST(test_ignores_surrounding_whitespace);
    RUN_TEST(test_accepts_the_range_limits);
    RUN_TEST(test_rejects_latitude_out_of_range);
    RUN_TEST(test_rejects_longitude_out_of_range);
    RUN_TEST(test_rejects_radius_out_of_range);
    RUN_TEST(test_rejects_empty_fields);
    RUN_TEST(test_rejects_text);
    RUN_TEST(test_rejects_special_number_formats);
    RUN_TEST(test_rejects_a_fractional_radius);
    RUN_TEST(test_rejects_a_radius_too_large_for_an_int);
    RUN_TEST(test_is_valid_rejects_not_a_number);
    return UNITY_END();
}
