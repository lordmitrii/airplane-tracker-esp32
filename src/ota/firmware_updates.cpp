#include "ota/firmware_updates.h"

#include "firmware_revision.h"

#if defined(FW_UPDATE_REVISION)
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <strings.h>

#include <algorithm>
#include <atomic>
#include <ctime>
#include <cstring>
#include <string>

#include "ota_manifest.h"

#include "ota_config.h"
#include "telemetry/health.h"

namespace
{
    std::atomic<int> updateProgress{OTA_IDLE};
}

// Let the application check its own startup before Arduino confirms the OTA slot.
extern "C" bool verifyRollbackLater()
{
    return true;
}

namespace
{
    constexpr char MANIFEST_URL[] = OTA_MANIFEST_URL;
    constexpr char OTA_NAMESPACE[] = "fw-update";
    constexpr char LAST_ATTEMPT[] = "last-attempt";
    constexpr uint32_t CHECK_INTERVAL_MS = 15 * 60 * 1000;
    constexpr uint32_t DOWNLOAD_LIMIT_MS = 3 * 60 * 1000;
    constexpr uint32_t TRIAL_LIMIT_MS = 10 * 60 * 1000;
    constexpr int REQUEST_TIMEOUT_MS = 10000;
    constexpr int MAX_MANIFEST_BYTES = 2048;
    constexpr std::time_t MIN_VALID_TIME = 1704067200;

    bool onTrial = false;
    uint32_t trialStartedAt = 0;

    class HttpsDownload
    {
    public:
        ~HttpsDownload()
        {
            if (client_)
            {
                esp_http_client_cleanup(client_);
            }
        }

        int64_t open(const char* url)
        {
            std::string next = url;
            const bool githubRelease = next.rfind("https://github.com/", 0) == 0;
            for (int redirects = 0; redirects <= 3; ++redirects)
            {
                const int64_t length = openRequest(next.c_str());
                if (status() == 200)
                {
                    return length;
                }
                if (!githubRelease || status() < 300 || status() >= 400 ||
                    (location_.rfind("https://github.com/", 0) != 0 &&
                     location_.rfind("https://release-assets.githubusercontent.com/", 0) != 0 &&
                     location_.rfind("https://objects.githubusercontent.com/", 0) != 0))
                {
                    return -1;
                }
                next = location_;
            }
            return -1;
        }

        int64_t openRequest(const char* url)
        {
            if (client_)
            {
                esp_http_client_cleanup(client_);
            }
            location_.clear();
            esp_http_client_config_t config{};
            config.url = url;
            config.crt_bundle_attach = esp_crt_bundle_attach;
            config.disable_auto_redirect = true;
            config.timeout_ms = REQUEST_TIMEOUT_MS;
            config.buffer_size = 4096;
            config.buffer_size_tx = 6144;
            config.user_data = this;
            config.event_handler = recordLocation;
            client_ = esp_http_client_init(&config);
            if (!client_ || esp_http_client_open(client_, 0) != ESP_OK)
            {
                return -1;
            }
            const int64_t length = esp_http_client_fetch_headers(client_);
            return esp_http_client_get_status_code(client_) == 200 ? length : -1;
        }

        int read(void* data, size_t size)
        {
            return esp_http_client_read(client_, static_cast<char*>(data), size);
        }

        bool complete() const
        {
            return esp_http_client_is_complete_data_received(client_);
        }

        int status() const
        {
            return client_ ? esp_http_client_get_status_code(client_) : 0;
        }

    private:
        static esp_err_t recordLocation(esp_http_client_event_t* event)
        {
            if (event->event_id == HTTP_EVENT_ON_HEADER &&
                strcasecmp(event->header_key, "Location") == 0 &&
                std::strlen(event->header_value) <= 4096)
            {
                static_cast<HttpsDownload*>(event->user_data)->location_ = event->header_value;
            }
            return ESP_OK;
        }

        esp_http_client_handle_t client_ = nullptr;
        std::string location_;
    };

    std::string fetchManifest()
    {
        HttpsDownload download;
        const int64_t length = download.open(MANIFEST_URL);
        const int status = download.status();
        if (status != 200)
        {
            if (status > 0)
            {
                Serial.printf("ota: manifest request returned HTTP %d\r\n", status);
            }
            else
            {
                Serial.println("ota: manifest request failed before an HTTP response");
            }
            return {};
        }
        if (length <= 0 || length > MAX_MANIFEST_BYTES)
        {
            Serial.println("ota: manifest has missing or invalid content length");
            return {};
        }
        std::string json(static_cast<size_t>(length), '\0');
        size_t received = 0;
        while (received < json.size())
        {
            const int count = download.read(json.data() + received, json.size() - received);
            if (count <= 0)
            {
                Serial.println("ota: manifest download incomplete");
                return {};
            }
            received += count;
        }
        if (!download.complete())
        {
            Serial.println("ota: manifest download incomplete");
            return {};
        }
        return json;
    }

    bool writeVerifiedImage(const OtaManifest& manifest, const esp_partition_t* partition)
    {
        HttpsDownload download;
        if (download.open(manifest.url.c_str()) != manifest.size)
        {
            return false;
        }
        esp_ota_handle_t handle;
        if (esp_ota_begin(partition, OTA_WITH_SEQUENTIAL_WRITES, &handle) != ESP_OK)
        {
            return false;
        }

        mbedtls_sha256_context hash;
        mbedtls_sha256_init(&hash);
        bool valid = mbedtls_sha256_starts(&hash, 0) == 0;
        const uint32_t startedAt = millis();
        uint8_t buffer[2048];
        uint32_t remaining = manifest.size;
        while (valid && remaining > 0 && millis() - startedAt < DOWNLOAD_LIMIT_MS)
        {
            const int count = download.read(buffer, std::min<size_t>(remaining, sizeof(buffer)));
            if (count <= 0)
            {
                break;
            }
            valid = mbedtls_sha256_update(&hash, buffer, count) == 0 &&
                    esp_ota_write(handle, buffer, count) == ESP_OK;
            remaining -= count;
            updateProgress.store(static_cast<int>(
                (manifest.size - remaining) * uint64_t{100} / manifest.size));
            delay(1);
        }

        updateProgress.store(OTA_VERIFYING);
        std::array<uint8_t, 32> digest{};
        valid = valid && remaining == 0 && download.complete() &&
                mbedtls_sha256_finish(&hash, digest.data()) == 0 && digest == manifest.sha256;
        mbedtls_sha256_free(&hash);
        if (!valid)
        {
            esp_ota_abort(handle);
            return false;
        }
        return esp_ota_end(handle) == ESP_OK;
    }

    void checkForUpdate()
    {
        const esp_partition_t* partition = esp_ota_get_next_update_partition(nullptr);
        if (!partition || partition == esp_ota_get_running_partition())
        {
            return;
        }

        Preferences history;
        if (!history.begin(OTA_NAMESPACE))
        {
            return;
        }
        const uint32_t revision =
            std::max<uint32_t>(FW_UPDATE_REVISION, history.getUInt(LAST_ATTEMPT, 0));
        const auto json = fetchManifest();
        if (json.empty())
        {
            return;
        }
        const auto manifest = parseOtaManifest(json, MANIFEST_URL, revision, partition->size);
        if (!manifest)
        {
            Serial.println("ota: manifest ignored (invalid or no newer eligible revision)");
            return;
        }

        Serial.printf("ota: downloading revision %lu\r\n", static_cast<unsigned long>(manifest->revision));
        updateProgress.store(0);
        if (!writeVerifiedImage(*manifest, partition))
        {
            Serial.println("ota: download or image verification failed");
            countOtaFailure();
            updateProgress.store(OTA_IDLE);
            return;
        }

        // Keep a failed revision from being reinstalled automatically after rollback.
        if (history.putUInt(LAST_ATTEMPT, manifest->revision) != sizeof(uint32_t) ||
            esp_ota_set_boot_partition(partition) != ESP_OK)
        {
            Serial.println("ota: could not schedule the verified image");
            countOtaFailure();
            updateProgress.store(OTA_IDLE);
            return;
        }
        history.end();
        Serial.println("ota: verified, restarting");
        updateProgress.store(OTA_RESTARTING);
        delay(750);
        saveRestartCause(RestartCause::OtaInstall);
        ESP.restart();
    }

    void updateTask(void*)
    {
        configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
        for (;;)
        {
            if (WiFi.status() == WL_CONNECTED && std::time(nullptr) >= MIN_VALID_TIME)
            {
                checkForUpdate();
                delay(CHECK_INTERVAL_MS);
            }
            else
            {
                delay(5000);
            }
        }
    }

    void startUpdateTask()
    {
        if (std::string_view(MANIFEST_URL).substr(0, 8) != "https://")
        {
            return;
        }
        IPAddress ignored;
        WiFi.hostByName("pool.ntp.org", ignored);

        if (xTaskCreate(updateTask, "firmware-update", 12288, nullptr, 1, nullptr) != pdPASS)
        {
            Serial.println("ota: could not start the update task");
        }
    }

    void rollBack(const char* reason)
    {
        Serial.printf("ota: %s, rolling back\r\n", reason);
        saveRestartCause(RestartCause::OtaRollback);
        esp_ota_mark_app_invalid_rollback_and_reboot();
        onTrial = false;
    }
}  // namespace
#endif

void startFirmwareUpdates(bool startupHealthy)
{
#if defined(FW_UPDATE_REVISION)
    esp_ota_img_states_t state;
    onTrial = esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
              state == ESP_OTA_IMG_PENDING_VERIFY;
    if (!startupHealthy)
    {
        if (onTrial)
        {
            rollBack("startup failed");
        }
        return;
    }

    if (onTrial)
    {
        trialStartedAt = millis();
        Serial.println("ota: new image on trial until flights are fetched");
        return;
    }
    startUpdateTask();
#else
    (void)startupHealthy;
#endif
}

void confirmFirmware()
{
#if defined(FW_UPDATE_REVISION)
    if (!onTrial)
    {
        return;
    }
    if (esp_ota_mark_app_valid_cancel_rollback() != ESP_OK)
    {
        Serial.println("ota: could not confirm the running image");
        return;
    }
    onTrial = false;
    Serial.println("ota: running image confirmed");
    startUpdateTask();
#endif
}

void expireFirmwareTrial()
{
#if defined(FW_UPDATE_REVISION)
    if (onTrial && millis() - trialStartedAt >= TRIAL_LIMIT_MS)
    {
        rollBack("no flights fetched");
    }
#endif
}

int firmwareUpdateProgress()
{
#if defined(FW_UPDATE_REVISION)
    return updateProgress.load();
#else
    return OTA_IDLE;
#endif
}
