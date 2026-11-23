#include "flight_tracker.h"

#include "nearest.h"
#include "parser.h"

namespace
{
    constexpr size_t ROUTE_CACHE_CAPACITY = 32;
    constexpr uint32_t ROUTE_TTL_SECONDS = 6 * 60 * 60;
    constexpr uint32_t UNKNOWN_ROUTE_TTL_SECONDS = 10 * 60;
    constexpr uint32_t MS_PER_SECOND = 1000;
}  // namespace

FlightTracker::FlightTracker(const TrackerConfig& config, HttpGetter& http, const Clock& clock)
    : config_(config),
      http_(http),
      clock_(clock),
      routeCache_(ROUTE_CACHE_CAPACITY, ROUTE_TTL_SECONDS, UNKNOWN_ROUTE_TTL_SECONDS)
{
}

PollResult FlightTracker::update()
{
    if (!isPollDue())
    {
        return {};
    }

    lastPollMs_ = clock_.nowMs();
    hasPolled_ = true;
    return pollNearestAircraft();
}

bool FlightTracker::isPollDue() const
{
    const uint32_t intervalMs = pollIntervalSeconds(config_.provider) * MS_PER_SECOND;
    return !hasPolled_ || clock_.nowMs() - lastPollMs_ >= intervalMs;
}

PollResult FlightTracker::pollNearestAircraft()
{
    const std::string url =
        buildNearbyUrl(config_.provider, config_.lat, config_.lon, config_.radiusNm);
    const HttpResponse response = http_.get(url);

    PollResult result;
    result.httpStatus = response.status;
    if (response.status != HTTP_STATUS_OK)
    {
        result.status = PollStatus::RequestFailed;
        return result;
    }

    const auto aircraft = parseAircraft(response.body);
    result.aircraftCount = aircraft.size();
    result.nearest = findNearestAirborne(aircraft, config_.lat, config_.lon);
    if (!result.nearest)
    {
        result.status = PollStatus::NothingAirborne;
        return result;
    }

    result.status = PollStatus::Found;
    result.route = lookupRoute(result.nearest->callsign);
    return result;
}

std::optional<Route> FlightTracker::lookupRoute(const std::string& callsign)
{
    const uint32_t nowSeconds = clock_.nowMs() / MS_PER_SECOND;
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

    const HttpResponse response = http_.get(url);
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
