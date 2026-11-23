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
    RouteCache(size_t capacity, uint32_t routeTtlMs, uint32_t unknownTtlMs);

    CacheResult get(const std::string &callsign, uint32_t nowMs);
    void putRoute(const std::string &callsign, const Route &route, uint32_t nowMs);
    void putUnknown(const std::string &callsign, uint32_t nowMs);

private:
    struct Entry
    {
        std::string callsign;
        std::optional<Route> route;
        uint32_t storedAtMs;
        uint32_t ttlMs;
    };

    void put(const std::string &callsign, std::optional<Route> route, uint32_t ttlMs,
             uint32_t nowMs);
    std::vector<Entry>::iterator find(const std::string &callsign);

    size_t capacity_;
    uint32_t routeTtlMs_;
    uint32_t unknownTtlMs_;
    std::vector<Entry> entries_;
};
