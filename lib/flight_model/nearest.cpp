#include "nearest.h"

#include "geo.h"
#include "interest.h"

std::optional<Aircraft> pickAircraft(const std::vector<Aircraft>& aircraft,
                                     double lat, double lon)
{
    const Aircraft *best = nullptr;
    double bestDistanceKm = 0.0;
    Interest bestInterest = Interest::Other;

    for (const Aircraft &candidate : aircraft)
    {
        if (candidate.onGround)
        {
            continue;
        }

        const double distance = distanceKm(lat, lon, candidate.lat, candidate.lon);
        const Interest interest = interestOf(candidate);
        if (best == nullptr || interest < bestInterest ||
            (interest == bestInterest && distance < bestDistanceKm))
        {
            bestInterest = interest;
            best = &candidate;
            bestDistanceKm = distance;
        }
    }

    if (best == nullptr)
    {
        return std::nullopt;
    }
    return *best;
}
