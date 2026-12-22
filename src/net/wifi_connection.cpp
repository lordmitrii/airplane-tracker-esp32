#include "net/wifi_connection.h"

#include <Arduino.h>
#include <WiFi.h>

#include "telemetry/health.h"

namespace
{
    constexpr uint32_t CONNECT_TIMEOUT_MS = 20000;
    constexpr uint32_t POLL_INTERVAL_MS = 250;
    constexpr int MAX_FAILED_ATTEMPTS_BEFORE_RESTART = 6;

    int failedAttempts = 0;

    bool connectWithSavedCredentials()
    {
        WiFi.disconnect();
        WiFi.mode(WIFI_STA);
        WiFi.begin();

        const uint32_t startMs = millis();
        while (WiFi.status() != WL_CONNECTED)
        {
            if (millis() - startMs >= CONNECT_TIMEOUT_MS)
            {
                return false;
            }
            delay(POLL_INTERVAL_MS);
        }
        return true;
    }
}  // namespace

bool ensureWifiConnected()
{
    if (WiFi.status() == WL_CONNECTED)
    {
        failedAttempts = 0;
        return true;
    }

    Serial.println("connecting to wifi");
    if (connectWithSavedCredentials())
    {
        Serial.println("wifi connected");
        countWifiReconnect();
        failedAttempts = 0;
        return true;
    }

    ++failedAttempts;
    Serial.printf("wifi connection failed (status %d)\r\n", WiFi.status());
    if (failedAttempts >= MAX_FAILED_ATTEMPTS_BEFORE_RESTART)
    {
        Serial.println("restarting to retry setup");
        saveRestartCause(RestartCause::WifiFailed);
        ESP.restart();
    }
    return false;
}
