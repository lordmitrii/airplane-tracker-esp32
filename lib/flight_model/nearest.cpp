#include "nearest.h"

#include "geo.h"

std::optional<Aircraft> findNearestAirborne(const std::vector<Aircraft>& aircraft,
                                            double lat, double lon)
{
    const Aircraft *nearest = nullptr;
    double nearestDistanceKm = 0.0;

    for (const Aircraft &candidate : aircraft)
    {
        if (candidate.onGround)
        {
            continue;
        }

        const double distance = distanceKm(lat, lon, candidate.lat, candidate.lon);
        if (nearest == nullptr || distance < nearestDistanceKm)
        {
            nearest = &candidate;
            nearestDistanceKm = distance;
        }
    }

    if (nearest == nullptr)
    {
        return std::nullopt;
    }
    return *nearest;
}
