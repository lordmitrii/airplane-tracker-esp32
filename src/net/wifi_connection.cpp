#include "net/wifi_connection.h"

#include <Arduino.h>
#include <WiFi.h>

namespace
{
    constexpr uint32_t POLL_INTERVAL_MS = 250;
}  // namespace

bool connectWifi(const char* ssid, const char* password, uint32_t timeoutMs)
{
    WiFi.disconnect();
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    const uint32_t startMs = millis();
    while (WiFi.status() != WL_CONNECTED)
    {
        if (millis() - startMs >= timeoutMs)
        {
            return false;
        }
        delay(POLL_INTERVAL_MS);
    }
    return true;
}
