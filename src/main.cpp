#include <Arduino.h>
#include <WiFi.h>

#include "net/http_client.h"
#include "net/wifi_connection.h"
#include "nearest.h"
#include "parser.h"
#include "provider.h"
#include "route.h"
#include "route_cache.h"
#include "secrets.h"

namespace
{
    constexpr int RADIUS_NM = 50;
    constexpr uint32_t WIFI_TIMEOUT_MS = 20000;
    constexpr uint32_t HTTP_TIMEOUT_MS = 10000;
    constexpr Provider PROVIDER = Provider::AdsbFi;

    constexpr size_t ROUTE_CACHE_CAPACITY = 32;
    constexpr uint32_t ROUTE_TTL_SECONDS = 6 * 60 * 60;
    constexpr uint32_t UNKNOWN_ROUTE_TTL_SECONDS = 10 * 60;

    uint32_t lastPollMs = 0;
    bool hasPolled = false;
    RouteCache routeCache(ROUTE_CACHE_CAPACITY, ROUTE_TTL_SECONDS, UNKNOWN_ROUTE_TTL_SECONDS);

    bool isPollDue()
    {
        const uint32_t intervalMs = pollIntervalSeconds(PROVIDER) * 1000;
        return !hasPolled || millis() - lastPollMs >= intervalMs;
    }

    std::optional<Route> fetchRoute(const std::string& callsign, uint32_t nowSeconds)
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
                routeCache.putRoute(callsign, *route, nowSeconds);
                return route;
            }
        }

        const bool isDefinitelyUnknown =
            response.status == HTTP_STATUS_OK || response.status == HTTP_STATUS_NOT_FOUND;
        if (isDefinitelyUnknown)
        {
            routeCache.putUnknown(callsign, nowSeconds);
        }
        return std::nullopt;
    }

    std::optional<Route> lookupRoute(const std::string& callsign)
    {
        const uint32_t nowSeconds = millis() / 1000;
        const CacheResult cached = routeCache.get(callsign, nowSeconds);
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

    void pollNearestAircraft()
    {
        lastPollMs = millis();
        hasPolled = true;

        const std::string url = buildNearbyUrl(PROVIDER, HOME_LAT, HOME_LON, RADIUS_NM);
        const HttpResponse response = httpGet(url, HTTP_TIMEOUT_MS);
        if (response.status != HTTP_STATUS_OK)
        {
            Serial.printf("aircraft request returned %d\r\n", response.status);
            return;
        }

        Serial.printf("response %u bytes, free heap %u, max block %u\r\n",
                      static_cast<unsigned>(response.body.size()), static_cast<unsigned>(ESP.getFreeHeap()),
                      static_cast<unsigned>(ESP.getMaxAllocHeap()));

        const auto aircraft = parseAircraft(response.body);
        const auto nearest = findNearestAirborne(aircraft, HOME_LAT, HOME_LON);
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
            Serial.printf("  %s > %s (%s)", route->originIata.c_str(),
                          route->destinationIata.c_str(), route->airline.c_str());
        }
        Serial.println();
    }
}  // namespace

void setup()
{
    Serial.begin(115200);
}

void loop()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("connecting to wifi");
        if (!connectWifi(WIFI_SSID, WIFI_PASSWORD, WIFI_TIMEOUT_MS))
        {
            Serial.printf("wifi connection failed (status %d)\r\n", WiFi.status());
            return;
        }
        Serial.println("wifi connected");
    }

    if (isPollDue())
    {
        pollNearestAircraft();
    }
    delay(100);
}
