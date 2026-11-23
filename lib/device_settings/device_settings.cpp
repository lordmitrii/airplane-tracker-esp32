#include "device_settings.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace
{
    constexpr double MAX_LATITUDE = 90.0;
    constexpr double MAX_LONGITUDE = 180.0;
    constexpr const char* WHITESPACE = " \t\r\n";
    constexpr const char* NUMBER_CHARACTERS = "0123456789+-.";
    constexpr const char* INTEGER_CHARACTERS = "0123456789+-";

    std::string normalise(const std::string& text)
    {
        const size_t first = text.find_first_not_of(WHITESPACE);
        if (first == std::string::npos)
        {
            return "";
        }
        const size_t last = text.find_last_not_of(WHITESPACE);

        std::string trimmed = text.substr(first, last - first + 1);
        std::replace(trimmed.begin(), trimmed.end(), ',', '.');
        return trimmed;
    }

    std::optional<double> parseNumber(const std::string& text)
    {
        const std::string value = normalise(text);
        if (value.empty() || value.find_first_not_of(NUMBER_CHARACTERS) != std::string::npos)
        {
            return std::nullopt;
        }

        char* end = nullptr;
        const double number = std::strtod(value.c_str(), &end);
        if (end != value.c_str() + value.size() || !std::isfinite(number))
        {
            return std::nullopt;
        }
        return number;
    }

    std::optional<int> parseInteger(const std::string& text)
    {
        const std::string value = normalise(text);
        if (value.empty() || value.find_first_not_of(INTEGER_CHARACTERS) != std::string::npos)
        {
            return std::nullopt;
        }

        char* end = nullptr;
        const long number = std::strtol(value.c_str(), &end, 10);
        const bool fitsInInt = number >= std::numeric_limits<int>::min() &&
                               number <= std::numeric_limits<int>::max();
        if (end != value.c_str() + value.size() || !fitsInInt)
        {
            return std::nullopt;
        }
        return static_cast<int>(number);
    }
}  // namespace

bool isValid(const Settings& settings)
{
    return settings.lat >= -MAX_LATITUDE && settings.lat <= MAX_LATITUDE &&
           settings.lon >= -MAX_LONGITUDE && settings.lon <= MAX_LONGITUDE &&
           settings.radiusNm >= MIN_RADIUS_NM && settings.radiusNm <= MAX_RADIUS_NM;
}

std::optional<Settings> parseSettings(const std::string& lat, const std::string& lon,
                                      const std::string& radiusNm)
{
    const auto parsedLat = parseNumber(lat);
    const auto parsedLon = parseNumber(lon);
    const auto parsedRadius = parseInteger(radiusNm);
    if (!parsedLat || !parsedLon || !parsedRadius)
    {
        return std::nullopt;
    }

    const Settings settings{*parsedLat, *parsedLon, *parsedRadius};
    if (!isValid(settings))
    {
        return std::nullopt;
    }
    return settings;
}
