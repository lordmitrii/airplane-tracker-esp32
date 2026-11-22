#include "provider.h"

#include <algorithm>
#include <cstdio>

namespace
{
    constexpr int MIN_RADIUS_NM = 1;
    constexpr int MAX_RADIUS_NM = 250;

    std::string format(const char* pattern, double lat, double lon, int radiusNm)
    {
        char url[160];
        std::snprintf(url, sizeof(url), pattern, lat, lon, radiusNm);
        return url;
    }
}  // namespace

std::string buildNearbyUrl(Provider provider, double lat, double lon, int radiusNm)
{
    const int radius = std::clamp(radiusNm, MIN_RADIUS_NM, MAX_RADIUS_NM);

    switch (provider)
    {
    case Provider::AdsbFi:
        return format("https://opendata.adsb.fi/api/v3/lat/%.4f/lon/%.4f/dist/%d", lat, lon, radius);
    case Provider::AdsbLol:
        return format("https://api.adsb.lol/v2/point/%.4f/%.4f/%d", lat, lon, radius);
    }
    return "";
}
