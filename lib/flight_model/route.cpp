#include "route.h"

#include <ArduinoJson.h>

namespace
{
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
