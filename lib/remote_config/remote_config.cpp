#include "remote_config.h"

#include <ArduinoJson.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace
{
    constexpr int DEFAULT_BRIGHTNESS = 50;
    constexpr uint32_t DEFAULT_ACCENT_COLOR = 0xFDE100;
    constexpr size_t COLOR_TEXT_LENGTH = 7;
    constexpr int HEX_BASE = 16;
    constexpr char FIRST_PRINTABLE = ' ';
    constexpr char LAST_PRINTABLE = '~';

    std::string sanitiseText(const char* text)
    {
        std::string clean;
        for (const char* c = text; *c != '\0' && clean.size() < MAX_IDLE_TEXT_LENGTH; ++c)
        {
            if (*c >= FIRST_PRINTABLE && *c <= LAST_PRINTABLE)
            {
                clean.push_back(*c);
            }
        }
        return clean;
    }

    std::optional<uint32_t> parseColor(const char* text)
    {
        const std::string value(text);
        const bool looksLikeColor =
            value.size() == COLOR_TEXT_LENGTH && value[0] == '#' &&
            std::all_of(value.begin() + 1, value.end(),
                        [](unsigned char c) { return std::isxdigit(c) != 0; });
        if (!looksLikeColor)
        {
            return std::nullopt;
        }
        return static_cast<uint32_t>(std::strtoul(value.c_str() + 1, nullptr, HEX_BASE));
    }
}  // namespace

bool operator==(const RemoteConfig& left, const RemoteConfig& right)
{
    return left.idleText == right.idleText && left.brightness == right.brightness &&
           left.accentColor == right.accentColor;
}

RemoteConfig defaultRemoteConfig()
{
    return RemoteConfig{"", DEFAULT_BRIGHTNESS, DEFAULT_ACCENT_COLOR};
}

std::optional<RemoteConfig> parseRemoteConfig(const std::string& json)
{
    if (json.size() > MAX_REMOTE_CONFIG_BYTES)
    {
        return std::nullopt;
    }

    JsonDocument document;
    if (deserializeJson(document, json) || !document.is<JsonObject>())
    {
        return std::nullopt;
    }

    RemoteConfig config = defaultRemoteConfig();
    const JsonObjectConst root = document.as<JsonObjectConst>();

    if (root["idleText"].is<const char*>())
    {
        config.idleText = sanitiseText(root["idleText"].as<const char*>());
    }
    if (root["brightness"].is<double>())
    {
        config.brightness = std::clamp(root["brightness"].as<int>(), MIN_BRIGHTNESS, MAX_BRIGHTNESS);
    }
    if (root["accentColor"].is<const char*>())
    {
        config.accentColor =
            parseColor(root["accentColor"].as<const char*>()).value_or(config.accentColor);
    }
    return config;
}
