#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "aircraft.h"
#include "clock.h"
#include "http_getter.h"
#include "provider.h"
#include "route.h"
#include "route_cache.h"

struct TrackerConfig
{
    double lat;
    double lon;
    int radiusNm;
    Provider provider;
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
    bool isPollDue() const;
    PollResult pollNearestAircraft();
    std::optional<Route> lookupRoute(const std::string& callsign);
    std::optional<Route> fetchRoute(const std::string& callsign, uint32_t nowSeconds);

    TrackerConfig config_;
    HttpGetter& http_;
    const Clock& clock_;
    RouteCache routeCache_;
    uint32_t lastPollMs_ = 0;
    bool hasPolled_ = false;
};
