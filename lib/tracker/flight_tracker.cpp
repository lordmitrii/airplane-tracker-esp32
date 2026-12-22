#include "flight_tracker.h"

#include "nearest.h"
#include "parser.h"

namespace
{
    constexpr size_t ROUTE_CACHE_CAPACITY = 32;
    constexpr uint32_t ROUTE_TTL_MS = 6 * 60 * 60 * 1000;
    constexpr uint32_t UNKNOWN_ROUTE_TTL_MS = 10 * 60 * 1000;
    constexpr uint32_t MS_PER_SECOND = 1000;

    constexpr int PROVIDER_FAILURE_THRESHOLD = 3;
    constexpr uint32_t PREFERRED_PROVIDER_RETRY_MS = 5 * 60 * 1000;

    struct RouteLookup
    {
        std::optional<Route> route;
        bool isDefinitive;
    };

    RouteLookup requestRoute(HttpGetter& http, const std::string& url,
                             std::optional<Route> (*parse)(const std::string&))
    {
        const HttpResponse response = http.get(url);
        if (response.status == HTTP_STATUS_OK)
        {
            return {parse(response.body), true};
        }
        return {std::nullopt, response.status == HTTP_STATUS_NOT_FOUND};
    }
}  // namespace

FlightTracker::FlightTracker(const TrackerConfig& config, HttpGetter& http, const Clock& clock)
    : config_(config),
      http_(http),
      clock_(clock),
      selector_(config.providers, PROVIDER_FAILURE_THRESHOLD, PREFERRED_PROVIDER_RETRY_MS),
      routeCache_(ROUTE_CACHE_CAPACITY, ROUTE_TTL_MS, UNKNOWN_ROUTE_TTL_MS)
{
}

PollResult FlightTracker::update()
{
    const uint32_t nowMs = clock_.nowMs();
    const Provider provider = selector_.current(nowMs);
    if (!isPollDue(provider, nowMs))
    {
        return {};
    }

    lastPollMs_ = nowMs;
    lastPolledProvider_ = provider;
    hasPolled_ = true;
    return pollNearestAircraft(provider);
}

bool FlightTracker::isPollDue(Provider provider, uint32_t nowMs) const
{
    const uint32_t intervalMs = pollIntervalSeconds(provider) * MS_PER_SECOND;
    const bool providerChanged = provider != lastPolledProvider_;
    return !hasPolled_ || providerChanged || nowMs - lastPollMs_ >= intervalMs;
}

PollResult FlightTracker::pollNearestAircraft(Provider provider)
{
    const std::string url = buildNearbyUrl(provider, config_.lat, config_.lon, config_.radiusNm);
    std::optional<std::vector<Aircraft>> aircraft;

    PollResult result;
    result.provider = provider;
    result.httpStatus = http_.stream(url, [&aircraft](ByteSource& body)
                                     { aircraft = parseAircraft(body); });
    if (!aircraft)
    {
        selector_.recordFailure(clock_.nowMs());
        result.status = PollStatus::RequestFailed;
        return result;
    }
    selector_.recordSuccess();

    result.aircraftCount = aircraft->size();
    result.nearest = findNearestAirborne(*aircraft, config_.lat, config_.lon);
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
    const uint32_t nowMs = clock_.nowMs();
    const CacheResult cached = routeCache_.get(callsign, nowMs);
    if (cached.state == CacheState::Known)
    {
        return cached.route;
    }
    if (cached.state == CacheState::Unknown)
    {
        return std::nullopt;
    }
    return fetchRoute(callsign, nowMs);
}

std::optional<Route> FlightTracker::fetchRoute(const std::string& callsign, uint32_t nowMs)
{
    const std::string url = buildRouteUrl(callsign);
    if (url.empty())
    {
        return std::nullopt;
    }

    const RouteLookup primary = requestRoute(http_, url, parseRoute);
    RouteLookup answer = primary;
    const std::string fallbackUrl = buildFallbackRouteUrl(callsign);
    if (!primary.route && !fallbackUrl.empty())
    {
        answer = requestRoute(http_, fallbackUrl, parseFallbackRoute);
    }

    if (answer.route)
    {
        routeCache_.putRoute(callsign, *answer.route, nowMs);
    }
    else if (primary.isDefinitive && answer.isDefinitive)
    {
        routeCache_.putUnknown(callsign, nowMs);
    }
    return answer.route;
}
