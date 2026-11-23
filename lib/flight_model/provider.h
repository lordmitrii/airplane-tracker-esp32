#pragma once

#include <string>

enum class Provider
{
    AdsbFi,
    AdsbLol,
};

std::string buildNearbyUrl(Provider provider, double lat, double lon, int radiusNm);

int pollIntervalSeconds(Provider provider);

const char* providerName(Provider provider);
