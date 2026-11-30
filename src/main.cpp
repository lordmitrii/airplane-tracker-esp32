#include <Arduino.h>

#include <optional>

#include "app/millis_clock.h"
#include "app/reset_button.h"
#include "app/restart_into_setup.h"
#include "config_sync.h"
#include "diagnostics/config_log.h"
#include "diagnostics/poll_log.h"
#include "diagnostics/status_monitor.h"
#include "flight_tracker.h"
#include "net/http_client.h"
#include "net/provisioning.h"
#include "net/wifi_connection.h"
#include "remote_config.h"
#include "storage/nvs_config_storage.h"
#include "storage/nvs_settings_store.h"

#ifndef REMOTE_CONFIG_URL
#define REMOTE_CONFIG_URL ""
#endif

namespace
{
    constexpr uint32_t STATUS_INTERVAL_MS = 30000;
    constexpr uint32_t HTTP_TIMEOUT_MS = 10000;
    constexpr uint32_t LOOP_DELAY_MS = 100;
    constexpr uint32_t RESTART_DELAY_MS = 2000;
    constexpr uint8_t BOOT_BUTTON_PIN = 0;
    constexpr uint32_t RESET_HOLD_MS = 5000;
    constexpr ConfigSyncTiming CONFIG_TIMING{5 * 60 * 1000, 60 * 1000}; // 5 minutes, 1 minute

    NvsSettingsStore settingsStore;
    NvsConfigStorage configStorage;
    StatusMonitor statusMonitor(STATUS_INTERVAL_MS);
    EspHttpGetter http(HTTP_TIMEOUT_MS);
    MillisClock systemClock;
    ResetButton resetButton(BOOT_BUTTON_PIN, RESET_HOLD_MS, systemClock);
    std::optional<ConfigSync> configSync;
    std::optional<FlightTracker> tracker;

    void syncConfig()
    {
        const ConfigSyncResult result = configSync->update();
        logConfigResult(result, configSync->config());
    }
}  // namespace

void setup()
{
    Serial.begin(115200);
    logResetReason();
    resetButton.begin();

    const std::optional<Settings> settings = provisionDevice(settingsStore);
    if (!settings)
    {
        Serial.println("setup incomplete, restarting");
        delay(RESTART_DELAY_MS);
        ESP.restart();
        return;
    }

    configSync.emplace(REMOTE_CONFIG_URL, CONFIG_TIMING, http, systemClock, configStorage);
    logConfigInUse(configSync->config());

    tracker.emplace(TrackerConfig{settings->lat,
                                  settings->lon,
                                  settings->radiusNm,
                                  {Provider::AdsbFi, Provider::AdsbLol}},
                    http, systemClock);
}

void loop()
{
    statusMonitor.update();

    if (resetButton.wasHeld())
    {
        restartIntoSetup(settingsStore, resetButton);
    }

    if (ensureWifiConnected())
    {
        syncConfig();
        logPollResult(tracker->update());
    }
    delay(LOOP_DELAY_MS);
}
