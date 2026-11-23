#pragma once

#include <optional>
#include <string>

constexpr double MAX_LATITUDE = 90.0;
constexpr double MAX_LONGITUDE = 180.0;
constexpr int MIN_RADIUS_NM = 1;
constexpr int MAX_RADIUS_NM = 250;
constexpr int DEFAULT_RADIUS_NM = 50;

struct Settings
{
    double lat;
    double lon;
    int radiusNm;
};

bool isValid(const Settings& settings);

std::optional<Settings> parseSettings(const std::string& lat, const std::string& lon,
                                      const std::string& radiusNm);
