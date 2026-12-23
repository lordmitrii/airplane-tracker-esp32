#include "parser.h"

#include <ArduinoJson.h>

#include <cstring>

namespace
{
    constexpr const char* GROUND_ALTITUDE = "ground";
    constexpr int MILITARY_FLAG = 1;

    std::string trim(const char* text)
    {
        const std::string value(text);
        const size_t first = value.find_first_not_of(' ');
        if (first == std::string::npos)
        {
            return "";
        }
        const size_t last = value.find_last_not_of(' ');
        return value.substr(first, last - first + 1);
    }

    bool isGround(JsonVariantConst altitude)
    {
        return altitude.is<const char*>() &&
               std::strcmp(altitude.as<const char*>(), GROUND_ALTITUDE) == 0;
    }

    JsonDocument buildFilter()
    {
        JsonDocument filter;
        JsonObject plane = filter["ac"].add<JsonObject>();
        plane["flight"] = true;
        plane["t"] = true;
        plane["alt_baro"] = true;
        plane["lat"] = true;
        plane["lon"] = true;
        plane["desc"] = true;
        plane["baro_rate"] = true;
        plane["geom_rate"] = true;
        plane["category"] = true;
        plane["dbFlags"] = true;
        return filter;
    }
}  // namespace

std::optional<std::vector<Aircraft>> parseAircraft(ByteSource& json)
{
    JsonDocument document;
    const DeserializationError error =
        deserializeJson(document, json, DeserializationOption::Filter(buildFilter()));
    if (error || !document["ac"].is<JsonArrayConst>())
    {
        return std::nullopt;
    }

    const JsonArrayConst planes = document["ac"];
    std::vector<Aircraft> aircraft;
    aircraft.reserve(planes.size());

    for (JsonObjectConst plane : planes)
    {
        if (!plane["lat"].is<double>() || !plane["lon"].is<double>())
        {
            continue;
        }

        const JsonVariantConst altitude = plane["alt_baro"];
        aircraft.push_back(Aircraft{
            trim(plane["flight"] | ""),
            trim(plane["t"] | ""),
            altitude.is<int>() ? altitude.as<int>() : 0,
            isGround(altitude),
            plane["lat"].as<double>(),
            plane["lon"].as<double>(),
            trim(plane["desc"] | ""),
            plane["baro_rate"] | (plane["geom_rate"] | 0),
            trim(plane["category"] | ""),
            ((plane["dbFlags"] | 0) & MILITARY_FLAG) != 0,
        });
    }
    return aircraft;
}
