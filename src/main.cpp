#include <Arduino.h>

#include "app/flight_tracker.h"
#include "diagnostics/status_monitor.h"
#include "net/wifi_connection.h"
#include "secrets.h"

namespace
{
    constexpr uint32_t STATUS_INTERVAL_MS = 30000;
    constexpr uint32_t LOOP_DELAY_MS = 100;
    constexpr int SEARCH_RADIUS_NM = 50;

    StatusMonitor statusMonitor(STATUS_INTERVAL_MS);
    FlightTracker tracker({HOME_LAT, HOME_LON, SEARCH_RADIUS_NM, Provider::AdsbFi});
}  // namespace

void setup()
{
    Serial.begin(115200);
    logResetReason();
}

void loop()
{
    statusMonitor.update();

    if (ensureWifiConnected(WIFI_SSID, WIFI_PASSWORD))
    {
        tracker.update();
    }
    delay(LOOP_DELAY_MS);
}
