#include <unity.h>

#include <string>

#include "remote_config.h"

void setUp() {}
void tearDown() {}

void test_parses_every_field()
{
    const auto config = parseRemoteConfig(R"json({
      "idleText": "Happy birthday",
      "brightness": 80,
      "accentColor": "#00ff7f"
    })json");

    TEST_ASSERT_TRUE(config.has_value());
    TEST_ASSERT_EQUAL_STRING("Happy birthday", config->idleText.c_str());
    TEST_ASSERT_EQUAL(80, config->brightness);
    TEST_ASSERT_EQUAL_HEX32(0x00FF7F, config->accentColor);
}

void test_missing_fields_use_defaults()
{
    const auto config = parseRemoteConfig("{}");

    TEST_ASSERT_TRUE(config.has_value());
    TEST_ASSERT_TRUE(*config == defaultRemoteConfig());
}

void test_brightness_is_clamped()
{
    TEST_ASSERT_EQUAL(100, parseRemoteConfig(R"({"brightness": 500})")->brightness);
    TEST_ASSERT_EQUAL(1, parseRemoteConfig(R"({"brightness": 0})")->brightness);
    TEST_ASSERT_EQUAL(1, parseRemoteConfig(R"({"brightness": -20})")->brightness);
}

void test_wrong_types_are_ignored()
{
    const auto config = parseRemoteConfig(R"json({
      "idleText": 5,
      "brightness": "bright",
      "accentColor": 123
    })json");

    TEST_ASSERT_TRUE(config.has_value());
    TEST_ASSERT_TRUE(*config == defaultRemoteConfig());
}

void test_invalid_colors_keep_the_default()
{
    const uint32_t defaultColor = defaultRemoteConfig().accentColor;
    TEST_ASSERT_EQUAL_HEX32(defaultColor, parseRemoteConfig(R"({"accentColor": "red"})")->accentColor);
    TEST_ASSERT_EQUAL_HEX32(defaultColor, parseRemoteConfig(R"({"accentColor": "00ff7f"})")->accentColor);
    TEST_ASSERT_EQUAL_HEX32(defaultColor, parseRemoteConfig(R"({"accentColor": "#00ff7"})")->accentColor);
    TEST_ASSERT_EQUAL_HEX32(defaultColor, parseRemoteConfig(R"({"accentColor": "#00ff7g"})")->accentColor);
}

void test_accepts_uppercase_and_lowercase_colors()
{
    TEST_ASSERT_EQUAL_HEX32(0xABCDEF, parseRemoteConfig(R"({"accentColor": "#ABCDEF"})")->accentColor);
    TEST_ASSERT_EQUAL_HEX32(0xABCDEF, parseRemoteConfig(R"({"accentColor": "#abcdef"})")->accentColor);
}

void test_idle_text_is_limited_and_printable_only()
{
    const std::string longText(100, 'a');
    const auto config = parseRemoteConfig(std::string(R"({"idleText": ")") + longText + R"("})");
    TEST_ASSERT_EQUAL(MAX_IDLE_TEXT_LENGTH, config->idleText.size());

    const auto accented = parseRemoteConfig(R"({"idleText": "café ✈ ok"})");
    TEST_ASSERT_EQUAL_STRING("caf  ok", accented->idleText.c_str());
}

void test_fields_it_does_not_know_are_ignored()
{
    const auto config = parseRemoteConfig(R"json({
      "lat": 40.4,
      "lon": -3.7,
      "radiusNm": 120,
      "somethingNew": true
    })json");

    TEST_ASSERT_TRUE(config.has_value());
    TEST_ASSERT_TRUE(*config == defaultRemoteConfig());
}

void test_rejects_invalid_json()
{
    TEST_ASSERT_FALSE(parseRemoteConfig("not json").has_value());
    TEST_ASSERT_FALSE(parseRemoteConfig("").has_value());
    TEST_ASSERT_FALSE(parseRemoteConfig(R"({"brightness": )").has_value());
}

void test_rejects_json_that_is_not_an_object()
{
    TEST_ASSERT_FALSE(parseRemoteConfig("[1, 2, 3]").has_value());
    TEST_ASSERT_FALSE(parseRemoteConfig("42").has_value());
    TEST_ASSERT_FALSE(parseRemoteConfig(R"("text")").has_value());
}

void test_rejects_a_file_over_the_size_limit()
{
    const std::string padding(MAX_REMOTE_CONFIG_BYTES, ' ');
    TEST_ASSERT_FALSE(parseRemoteConfig("{}" + padding).has_value());
}

void test_configs_with_equal_values_are_equal()
{
    const auto first = parseRemoteConfig(R"({"brightness": 70})");
    const auto second = parseRemoteConfig(R"({  "brightness" : 70  })");
    const auto different = parseRemoteConfig(R"({"brightness": 71})");

    TEST_ASSERT_TRUE(*first == *second);
    TEST_ASSERT_FALSE(*first == *different);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_parses_every_field);
    RUN_TEST(test_missing_fields_use_defaults);
    RUN_TEST(test_brightness_is_clamped);
    RUN_TEST(test_wrong_types_are_ignored);
    RUN_TEST(test_invalid_colors_keep_the_default);
    RUN_TEST(test_accepts_uppercase_and_lowercase_colors);
    RUN_TEST(test_idle_text_is_limited_and_printable_only);
    RUN_TEST(test_fields_it_does_not_know_are_ignored);
    RUN_TEST(test_rejects_invalid_json);
    RUN_TEST(test_rejects_json_that_is_not_an_object);
    RUN_TEST(test_rejects_a_file_over_the_size_limit);
    RUN_TEST(test_configs_with_equal_values_are_equal);
    return UNITY_END();
}
