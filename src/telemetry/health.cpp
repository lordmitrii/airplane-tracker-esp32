#include "telemetry/health.h"

#include <Preferences.h>
#include <esp_system.h>

#include <atomic>

namespace
{
    constexpr char NVS_NAMESPACE[] = "telemetry";
    constexpr char BOOTS_KEY[] = "boots";
    constexpr char CAUSE_KEY[] = "cause";

    uint32_t boots = 0;
    int restartCause = 0;
    std::atomic<uint32_t> fetchOk{0};
    std::atomic<uint32_t> fetchFail{0};
    std::atomic<int> fetchStatus{0};
    std::atomic<uint32_t> wifiReconnects{0};
    std::atomic<uint32_t> otaFail{0};
}  // namespace

void recordBoot()
{
    Preferences preferences;
    if (!preferences.begin(NVS_NAMESPACE, false))
    {
        return;
    }
    boots = preferences.getUInt(BOOTS_KEY, 0) + 1;
    preferences.putUInt(BOOTS_KEY, boots);
    restartCause = preferences.getInt(CAUSE_KEY, 0);
    if (restartCause != 0)
    {
        preferences.remove(CAUSE_KEY);
    }
}

void saveRestartCause(RestartCause cause)
{
    Preferences preferences;
    if (preferences.begin(NVS_NAMESPACE, false))
    {
        preferences.putInt(CAUSE_KEY, static_cast<int>(cause));
    }
}

void countFetch(bool succeeded, int httpStatus)
{
    if (succeeded)
    {
        ++fetchOk;
        return;
    }
    ++fetchFail;
    fetchStatus = httpStatus;
}

void countWifiReconnect()
{
    ++wifiReconnects;
}

void countOtaFailure()
{
    ++otaFail;
}

HealthCounts healthCounts()
{
    return {boots,           static_cast<int>(esp_reset_reason()),
            restartCause,    fetchOk.load(),
            fetchFail.load(), fetchStatus.load(),
            wifiReconnects.load(), otaFail.load()};
}
