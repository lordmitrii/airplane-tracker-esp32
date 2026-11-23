#include <Arduino.h>

#include <optional>

#include "app/restart_into_setup.h"
#include "app/millis_clock.h"
#include "app/reset_button.h"
#include "diagnostics/poll_log.h"
#include "diagnostics/status_monitor.h"
#include "flight_tracker.h"
#include "net/http_client.h"
#include "net/provisioning.h"
#include "net/wifi_connection.h"
#include "storage/nvs_settings_store.h"

namespace
{
    constexpr uint32_t STATUS_INTERVAL_MS = 30000;
    constexpr uint32_t HTTP_TIMEOUT_MS = 10000;
    constexpr uint32_t LOOP_DELAY_MS = 100;
    constexpr uint32_t RESTART_DELAY_MS = 2000;
    constexpr uint8_t BOOT_BUTTON_PIN = 0;
    constexpr uint32_t RESET_HOLD_MS = 5000;

    NvsSettingsStore settingsStore;
    StatusMonitor statusMonitor(STATUS_INTERVAL_MS);
    EspHttpGetter http(HTTP_TIMEOUT_MS);
    MillisClock systemClock;
    ResetButton resetButton(BOOT_BUTTON_PIN, RESET_HOLD_MS, systemClock);
    std::optional<FlightTracker> tracker;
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
        logPollResult(tracker->update());
    }
    delay(LOOP_DELAY_MS);
}
