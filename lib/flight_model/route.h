#pragma once

#include <optional>
#include <string>

struct Route
{
    std::string airline;
    std::string originIata;
    std::string destinationIata;
};

std::optional<Route> parseRoute(const std::string& json);

std::string buildRouteUrl(const std::string& callsign);

std::optional<Route> parseFallbackRoute(const std::string& json);

std::string buildFallbackRouteUrl(const std::string& callsign);
