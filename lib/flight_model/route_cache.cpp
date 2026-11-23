#include "route_cache.h"

#include <algorithm>
#include <utility>

RouteCache::RouteCache(size_t capacity, uint32_t routeTtlMs, uint32_t unknownTtlMs)
    : capacity_(capacity), routeTtlMs_(routeTtlMs), unknownTtlMs_(unknownTtlMs)
{
    entries_.reserve(capacity);
}

CacheResult RouteCache::get(const std::string &callsign, uint32_t nowMs)
{
    const auto entry = find(callsign);
    if (entry == entries_.end())
    {
        return {CacheState::Missing, {}};
    }

    if (nowMs - entry->storedAtMs >= entry->ttlMs)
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

void RouteCache::putRoute(const std::string &callsign, const Route &route, uint32_t nowMs)
{
    put(callsign, route, routeTtlMs_, nowMs);
}

void RouteCache::putUnknown(const std::string &callsign, uint32_t nowMs)
{
    put(callsign, std::nullopt, unknownTtlMs_, nowMs);
}

void RouteCache::put(const std::string &callsign, std::optional<Route> route, uint32_t ttlMs,
                     uint32_t nowMs)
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

    entries_.push_back({callsign, std::move(route), nowMs, ttlMs});
}

std::vector<RouteCache::Entry>::iterator RouteCache::find(const std::string &callsign)
{
    return std::find_if(entries_.begin(), entries_.end(),
                        [&callsign](const Entry &entry)
                        { return entry.callsign == callsign; });
}
