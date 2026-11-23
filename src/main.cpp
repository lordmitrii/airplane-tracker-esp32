#include <Arduino.h>

#include "app/millis_clock.h"
#include "diagnostics/poll_log.h"
#include "diagnostics/status_monitor.h"
#include "flight_tracker.h"
#include "net/http_client.h"
#include "net/wifi_connection.h"
#include "secrets.h"

namespace
{
    constexpr uint32_t STATUS_INTERVAL_MS = 30000;
    constexpr uint32_t HTTP_TIMEOUT_MS = 10000;
    constexpr uint32_t LOOP_DELAY_MS = 100;
    constexpr int SEARCH_RADIUS_NM = 50;

    StatusMonitor statusMonitor(STATUS_INTERVAL_MS);
    EspHttpGetter http(HTTP_TIMEOUT_MS);
    MillisClock systemClock;
    FlightTracker tracker({HOME_LAT, HOME_LON, SEARCH_RADIUS_NM, {Provider::AdsbFi, Provider::AdsbLol}},
                          http, systemClock);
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
        logPollResult(tracker.update());
    }
    delay(LOOP_DELAY_MS);
}
