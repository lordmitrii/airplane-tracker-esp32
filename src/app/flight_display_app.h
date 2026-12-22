#pragma once

#include <optional>

#include "app/millis_clock.h"
#include "app/reset_button.h"
#include "config_sync.h"
#include "diagnostics/status_monitor.h"
#include "display/flight_display.h"
#include "flight_tracker.h"
#include "net/http_client.h"
#include "storage/nvs_config_storage.h"
#include "storage/nvs_settings_store.h"

class FlightDisplayApp
{
public:
    FlightDisplayApp();
    FlightDisplayApp(const FlightDisplayApp&) = delete;
    FlightDisplayApp& operator=(const FlightDisplayApp&) = delete;

    void begin();
    void tick();

private:
    void syncConfig();
    void pollFlights();

    NvsSettingsStore settingsStore_;
    NvsConfigStorage configStorage_;
    StatusMonitor statusMonitor_;
    EspHttpGetter http_;
    MillisClock systemClock_;
    ResetButton resetButton_;
    FlightDisplay display_;
    std::optional<ConfigSync> configSync_;
    std::optional<FlightTracker> tracker_;
};
