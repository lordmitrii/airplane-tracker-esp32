#include "route.h"

#include <ArduinoJson.h>

#include <algorithm>
#include <cctype>

namespace
{
    constexpr size_t MAX_CALLSIGN_LENGTH = 8;

    bool isValidCallsign(const std::string& callsign)
    {
        return !callsign.empty() && callsign.size() <= MAX_CALLSIGN_LENGTH &&
               std::all_of(callsign.begin(), callsign.end(),
                           [](unsigned char c) { return std::isalnum(c) != 0; });
    }

    JsonDocument buildFilter()
    {
        JsonDocument filter;
        JsonObject flightRoute = filter["response"]["flightroute"].to<JsonObject>();
        flightRoute["airline"]["name"] = true;
        flightRoute["origin"]["iata_code"] = true;
        flightRoute["destination"]["iata_code"] = true;
        return filter;
    }
}  // namespace

std::optional<Route> parseRoute(const std::string& json)
{
    JsonDocument document;
    const DeserializationError error =
        deserializeJson(document, json, DeserializationOption::Filter(buildFilter()));
    if (error)
    {
        return std::nullopt;
    }

    const JsonObjectConst flightRoute = document["response"]["flightroute"];
    const std::string origin = flightRoute["origin"]["iata_code"] | "";
    const std::string destination = flightRoute["destination"]["iata_code"] | "";
    if (origin.empty() || destination.empty())
    {
        return std::nullopt;
    }

    return Route{flightRoute["airline"]["name"] | "", origin, destination};
}

std::string buildRouteUrl(const std::string& callsign)
{
    if (!isValidCallsign(callsign))
    {
        return "";
    }
    return "https://api.adsbdb.com/v0/callsign/" + callsign;
}
