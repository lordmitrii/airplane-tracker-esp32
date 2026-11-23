#include "app/flight_tracker.h"

#include <Arduino.h>

#include "net/http_client.h"
#include "nearest.h"
#include "parser.h"

namespace
{
    constexpr uint32_t HTTP_TIMEOUT_MS = 10000;

    constexpr size_t ROUTE_CACHE_CAPACITY = 32;
    constexpr uint32_t ROUTE_TTL_SECONDS = 6 * 60 * 60;
    constexpr uint32_t UNKNOWN_ROUTE_TTL_SECONDS = 10 * 60;
}  // namespace

FlightTracker::FlightTracker(const TrackerConfig& config)
    : config_(config),
      routeCache_(ROUTE_CACHE_CAPACITY, ROUTE_TTL_SECONDS, UNKNOWN_ROUTE_TTL_SECONDS)
{
}

void FlightTracker::update()
{
    if (isPollDue())
    {
        pollNearestAircraft();
    }
}

bool FlightTracker::isPollDue() const
{
    const uint32_t intervalMs = pollIntervalSeconds(config_.provider) * 1000;
    return !hasPolled_ || millis() - lastPollMs_ >= intervalMs;
}

void FlightTracker::pollNearestAircraft()
{
    lastPollMs_ = millis();
    hasPolled_ = true;

    const std::string url =
        buildNearbyUrl(config_.provider, config_.lat, config_.lon, config_.radiusNm);
    const HttpResponse response = httpGet(url, HTTP_TIMEOUT_MS);
    if (response.status != HTTP_STATUS_OK)
    {
        Serial.printf("aircraft request returned %d\r\n", response.status);
        return;
    }

    const auto aircraft = parseAircraft(response.body);
    const auto nearest = findNearestAirborne(aircraft, config_.lat, config_.lon);
    if (!nearest)
    {
        Serial.printf("%u aircraft, none airborne\r\n", static_cast<unsigned>(aircraft.size()));
        return;
    }

    Serial.printf("%u aircraft, nearest: %s %s %d ft", static_cast<unsigned>(aircraft.size()),
                  nearest->callsign.c_str(), nearest->type.c_str(), nearest->altitudeFt);

    const auto route = lookupRoute(nearest->callsign);
    if (route)
    {
        Serial.printf("  %s > %s (%s)", route->originIata.c_str(), route->destinationIata.c_str(),
                      route->airline.c_str());
    }
    Serial.println();
}

std::optional<Route> FlightTracker::lookupRoute(const std::string& callsign)
{
    const uint32_t nowSeconds = millis() / 1000;
    const CacheResult cached = routeCache_.get(callsign, nowSeconds);
    if (cached.state == CacheState::Known)
    {
        return cached.route;
    }
    if (cached.state == CacheState::Unknown)
    {
        return std::nullopt;
    }
    return fetchRoute(callsign, nowSeconds);
}

std::optional<Route> FlightTracker::fetchRoute(const std::string& callsign, uint32_t nowSeconds)
{
    const std::string url = buildRouteUrl(callsign);
    if (url.empty())
    {
        return std::nullopt;
    }

    const HttpResponse response = httpGet(url, HTTP_TIMEOUT_MS);
    if (response.status == HTTP_STATUS_OK)
    {
        const auto route = parseRoute(response.body);
        if (route)
        {
            routeCache_.putRoute(callsign, *route, nowSeconds);
            return route;
        }
    }

    const bool isDefinitelyUnknown =
        response.status == HTTP_STATUS_OK || response.status == HTTP_STATUS_NOT_FOUND;
    if (isDefinitelyUnknown)
    {
        routeCache_.putUnknown(callsign, nowSeconds);
    }
    return std::nullopt;
}
