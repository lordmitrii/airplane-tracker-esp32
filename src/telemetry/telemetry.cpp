#include "telemetry/telemetry.h"

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <esp_ota_ops.h>
#include <nvs.h>

#include <string>

#include "firmware_revision.h"
#include "ota/firmware_updates.h"
#include "telemetry/health.h"
#include "telemetry_line.h"

#if defined(TELEMETRY_PROVISION)
#include "telemetry_config.h"
#endif

#ifndef FW_UPDATE_REVISION
#define FW_UPDATE_REVISION 0
#endif

namespace
{
    constexpr char NVS_NAMESPACE[] = "telemetry";
    constexpr char URL_KEY[] = "url";
    constexpr char USER_KEY[] = "user";
    constexpr char TOKEN_KEY[] = "token";
    constexpr uint32_t SEND_INTERVAL_MS = 60000;
    constexpr int REQUEST_TIMEOUT_MS = 10000;
    constexpr uint32_t MIN_TLS_BLOCK = 32768;

    struct Target
    {
        String url;
        String user;
        String token;
    };

    Target storedTarget()
    {
        Preferences preferences;
        if (!preferences.begin(NVS_NAMESPACE, false))
        {
            return {};
        }
        return {preferences.getString(URL_KEY, ""), preferences.getString(USER_KEY, ""),
                preferences.getString(TOKEN_KEY, "")};
    }

    StorageUse storageUse()
    {
        static const uint32_t firmwareBytes = ESP.getSketchSize();
        nvs_stats_t nvs{};
        nvs_get_stats(nullptr, &nvs);
        return {firmwareBytes, esp_ota_get_running_partition()->size,
                static_cast<uint32_t>(nvs.used_entries), static_cast<uint32_t>(nvs.total_entries)};
    }

    void send(const Target& target)
    {
        const std::string line = telemetryLine({FW_UPDATE_REVISION, millis() / 1000,
                                                ESP.getFreeHeap(), ESP.getMinFreeHeap(),
                                                ESP.getMaxAllocHeap(), WiFi.RSSI(),
                                                healthCounts(), storageUse()});

        esp_http_client_config_t config{};
        config.url = target.url.c_str();
        config.username = target.user.c_str();
        config.password = target.token.c_str();
        config.auth_type = HTTP_AUTH_TYPE_BASIC;
        config.method = HTTP_METHOD_POST;
        config.crt_bundle_attach = esp_crt_bundle_attach;
        config.timeout_ms = REQUEST_TIMEOUT_MS;
        config.buffer_size_tx = 1024;

        esp_http_client_handle_t client = esp_http_client_init(&config);
        if (!client)
        {
            return;
        }
        esp_http_client_set_header(client, "Content-Type", "text/plain");
        esp_http_client_set_post_field(client, line.c_str(), line.size());

        const esp_err_t error = esp_http_client_perform(client);
        if (error != ESP_OK)
        {
            Serial.printf("telemetry: %s\r\n", esp_err_to_name(error));
        }
        else
        {
            Serial.printf("telemetry: HTTP %d\r\n", esp_http_client_get_status_code(client));
        }
        esp_http_client_cleanup(client);
    }

    void telemetryTask(void*)
    {
        for (;;)
        {
            const Target target = storedTarget();
            if (!target.token.isEmpty() && WiFi.status() == WL_CONNECTED &&
                firmwareUpdateProgress() == OTA_IDLE)
            {
                if (ESP.getMaxAllocHeap() >= MIN_TLS_BLOCK)
                {
                    send(target);
                }
                else
                {
                    Serial.println("telemetry: skipped, low memory");
                }
            }
            delay(SEND_INTERVAL_MS);
        }
    }
}  // namespace

void saveTelemetryConfig()
{
#if defined(TELEMETRY_PROVISION)
    Preferences preferences;
    const bool saved = preferences.begin(NVS_NAMESPACE, false) &&
                       preferences.putString(URL_KEY, TELEMETRY_URL) > 0 &&
                       preferences.putString(USER_KEY, TELEMETRY_USER) > 0 &&
                       preferences.putString(TOKEN_KEY, TELEMETRY_TOKEN) > 0;
    Serial.println(saved ? "telemetry: config saved" : "telemetry: config not saved");
#endif
}

void startTelemetry()
{
    if (xTaskCreate(telemetryTask, "telemetry", 10240, nullptr, 1, nullptr) != pdPASS)
    {
        Serial.println("telemetry: could not start");
    }
}
