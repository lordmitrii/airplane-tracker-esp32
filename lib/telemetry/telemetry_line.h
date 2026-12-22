#pragma once

#include <cstdint>
#include <string>

struct HealthCounts
{
    uint32_t boots;
    int resetReason;
    int restartCause;
    uint32_t fetchOk;
    uint32_t fetchFail;
    int fetchStatus;
    uint32_t wifiReconnects;
    uint32_t otaFail;
};

struct TelemetrySample
{
    uint32_t firmware;
    uint32_t uptimeSeconds;
    uint32_t heapFree;
    uint32_t heapMin;
    uint32_t heapBlock;
    int rssi;
    HealthCounts health;
};

std::string telemetryLine(const TelemetrySample& sample);
