#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "aircraft.h"
#include "clock.h"
#include "http_getter.h"
#include "provider.h"
#include "provider_selector.h"
#include "route.h"
#include "route_cache.h"

struct TrackerConfig
{
    double lat;
    double lon;
    int radiusNm;
    std::vector<Provider> providers;
};

enum class PollStatus
{
    NotDue,
    RequestFailed,
    NothingAirborne,
    Found,
};

struct PollResult
{
    PollStatus status = PollStatus::NotDue;
    Provider provider = Provider::AdsbFi;
    int httpStatus = 0;
    size_t aircraftCount = 0;
    std::optional<Aircraft> nearest;
    std::optional<Route> route;
};

class FlightTracker
{
public:
    FlightTracker(const TrackerConfig& config, HttpGetter& http, const Clock& clock);

    PollResult update();

private:
    bool isPollDue(Provider provider, uint32_t nowMs) const;
    PollResult pollNearestAircraft(Provider provider);
    std::optional<Route> lookupRoute(const std::string& callsign);
    std::optional<Route> fetchRoute(const std::string& callsign, uint32_t nowMs);

    TrackerConfig config_;
    HttpGetter& http_;
    const Clock& clock_;
    ProviderSelector selector_;
    RouteCache routeCache_;
    Provider lastPolledProvider_ = Provider::AdsbFi;
    uint32_t lastPollMs_ = 0;
    bool hasPolled_ = false;
};
