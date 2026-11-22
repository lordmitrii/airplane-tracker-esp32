#include "route_cache.h"

#include <algorithm>
#include <utility>

RouteCache::RouteCache(size_t capacity, uint32_t routeTtlSeconds, uint32_t unknownTtlSeconds)
    : capacity_(capacity), routeTtlSeconds_(routeTtlSeconds), unknownTtlSeconds_(unknownTtlSeconds)
{
    entries_.reserve(capacity);
}

CacheResult RouteCache::get(const std::string &callsign, uint32_t nowSeconds)
{
    const auto entry = find(callsign);
    if (entry == entries_.end())
    {
        return {CacheState::Missing, {}};
    }

    if (nowSeconds >= entry->expiresAtSeconds)
    {
        entries_.erase(entry);
        return {CacheState::Missing, {}};
    }

    if (!entry->route)
    {
        return {CacheState::Unknown, {}};
    }
    return {CacheState::Known, *entry->route};
}

void RouteCache::putRoute(const std::string &callsign, const Route &route, uint32_t nowSeconds)
{
    put(callsign, route, routeTtlSeconds_, nowSeconds);
}

void RouteCache::putUnknown(const std::string &callsign, uint32_t nowSeconds)
{
    put(callsign, std::nullopt, unknownTtlSeconds_, nowSeconds);
}

void RouteCache::put(const std::string &callsign, std::optional<Route> route, uint32_t ttlSeconds,
                     uint32_t nowSeconds)
{
    const auto existing = find(callsign);
    if (existing != entries_.end())
    {
        entries_.erase(existing);
    }
    else if (entries_.size() >= capacity_ && !entries_.empty())
    {
        entries_.erase(entries_.begin());
    }

    entries_.push_back({callsign, std::move(route), nowSeconds + ttlSeconds});
}

std::vector<RouteCache::Entry>::iterator RouteCache::find(const std::string &callsign)
{
    return std::find_if(entries_.begin(), entries_.end(),
                        [&callsign](const Entry &entry)
                        { return entry.callsign == callsign; });
}
