#pragma once

#include <cstdint>
#include <optional>
#include <string>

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

class FlightTracker
{
public:
    explicit FlightTracker(const TrackerConfig& config);

    void update();

private:
    bool isPollDue() const;
    void pollNearestAircraft();
    std::optional<Route> lookupRoute(const std::string& callsign);
    std::optional<Route> fetchRoute(const std::string& callsign, uint32_t nowSeconds);

    TrackerConfig config_;
    RouteCache routeCache_;
    uint32_t lastPollMs_ = 0;
    bool hasPolled_ = false;
};
