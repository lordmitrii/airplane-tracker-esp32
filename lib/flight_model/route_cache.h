#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "route.h"

enum class CacheState
{
    Missing,
    Known,
    Unknown,
};

struct CacheResult
{
    CacheState state;
    Route route;
};

class RouteCache
{
public:
    RouteCache(size_t capacity, uint32_t routeTtlSeconds, uint32_t unknownTtlSeconds);

    CacheResult get(const std::string &callsign, uint32_t nowSeconds);
    void putRoute(const std::string &callsign, const Route &route, uint32_t nowSeconds);
    void putUnknown(const std::string &callsign, uint32_t nowSeconds);

private:
    struct Entry
    {
        std::string callsign;
        std::optional<Route> route;
        uint32_t expiresAtSeconds;
    };

    void put(const std::string &callsign, std::optional<Route> route, uint32_t ttlSeconds,
             uint32_t nowSeconds);
    std::vector<Entry>::iterator find(const std::string &callsign);

    size_t capacity_;
    uint32_t routeTtlSeconds_;
    uint32_t unknownTtlSeconds_;
    std::vector<Entry> entries_;
};
