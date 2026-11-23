#include "net/wifi_connection.h"

#include <Arduino.h>
#include <WiFi.h>

namespace
{
    constexpr uint32_t CONNECT_TIMEOUT_MS = 20000;
    constexpr uint32_t POLL_INTERVAL_MS = 250;

    bool connect(const char* ssid, const char* password)
    {
        WiFi.disconnect();
        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid, password);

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

bool ensureWifiConnected(const char* ssid, const char* password)
{
    if (WiFi.status() == WL_CONNECTED)
    {
        return true;
    }

    Serial.println("connecting to wifi");
    if (!connect(ssid, password))
    {
        Serial.printf("wifi connection failed (status %d)\r\n", WiFi.status());
        return false;
    }

    Serial.println("wifi connected");
    return true;
}
