#include "geo.h"

#include <cmath>

namespace
{
    constexpr double EARTH_RADIUS_KM = 6371.0;
    constexpr double PI = 3.14159265358979323846;

    double toRadians(double degrees)
    {
        return degrees * PI / 180.0;
    }

} // namespace

double distanceKm(double lat1, double lon1, double lat2, double lon2)
{
    const double lat1Rad = toRadians(lat1);
    const double lat2Rad = toRadians(lat2);
    const double dLat = toRadians(lat2 - lat1);
    const double dLon = toRadians(lon2 - lon1);

    const double a = std::sin(dLat / 2) * std::sin(dLat / 2) +
                     std::cos(lat1Rad) * std::cos(lat2Rad) *
                         std::sin(dLon / 2) * std::sin(dLon / 2);
    const double c = 2 * std::atan2(std::sqrt(a), std::sqrt(1 - a));

    return EARTH_RADIUS_KM * c;
}
