#include "route.h"

#include <ArduinoJson.h>

#include <algorithm>
#include <cctype>

namespace
{
    constexpr size_t MAX_CALLSIGN_LENGTH = 8;
    constexpr size_t IATA_CODE_LENGTH = 3;
    constexpr size_t FALLBACK_FOLDER_LENGTH = 2;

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

std::optional<Route> parseFallbackRoute(const std::string& json)
{
    JsonDocument filter;
    filter["_airport_codes_iata"] = true;

    JsonDocument document;
    if (deserializeJson(document, json, DeserializationOption::Filter(filter)))
    {
        return std::nullopt;
    }

    const std::string codes = document["_airport_codes_iata"] | "";
    const size_t firstDash = codes.find('-');
    if (firstDash != IATA_CODE_LENGTH)
    {
        return std::nullopt;
    }

    const std::string destination = codes.substr(codes.rfind('-') + 1);
    if (destination.size() != IATA_CODE_LENGTH)
    {
        return std::nullopt;
    }
    return Route{"", codes.substr(0, firstDash), destination};
}

std::string buildFallbackRouteUrl(const std::string& callsign)
{
    if (!isValidCallsign(callsign) || callsign.size() < FALLBACK_FOLDER_LENGTH)
    {
        return "";
    }
    return "https://vrs-standing-data.adsb.lol/routes/" +
           callsign.substr(0, FALLBACK_FOLDER_LENGTH) + "/" + callsign + ".json";
}
