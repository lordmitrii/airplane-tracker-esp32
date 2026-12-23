#include "app/flight_display_app.h"

#include <Arduino.h>
#include <WiFi.h>

#include "app/restart_into_setup.h"
#include "audio/setup_audio.h"
#include "diagnostics/config_log.h"
#include "diagnostics/poll_log.h"
#include "net/provisioning.h"
#include "net/wifi_connection.h"
#include "ota/firmware_updates.h"
#include "telemetry/health.h"
#include "telemetry/telemetry.h"

#ifndef REMOTE_CONFIG_URL
#define REMOTE_CONFIG_URL ""
#endif

namespace
{
    constexpr uint32_t STATUS_INTERVAL_MS = 30000;
    constexpr uint32_t HTTP_TIMEOUT_MS = 10000;
    constexpr uint32_t LOOP_DELAY_MS = 30;
    constexpr uint32_t RESTART_DELAY_MS = 2000;
    constexpr uint8_t BOOT_BUTTON_PIN = 0;
    constexpr uint32_t RESET_HOLD_MS = 5000;
    constexpr ConfigSyncTiming CONFIG_TIMING{5 * 60 * 1000, 60 * 1000};
}  // namespace

FlightDisplayApp::FlightDisplayApp()
    : statusMonitor_(STATUS_INTERVAL_MS),
      http_(HTTP_TIMEOUT_MS),
      resetButton_(BOOT_BUTTON_PIN, RESET_HOLD_MS, systemClock_)
{
}

void FlightDisplayApp::begin()
{
    Serial.begin(115200);
    logResetReason();
    recordBoot();
    saveTelemetryConfig();
    resetButton_.begin();

    const bool displayReady = display_.begin();
    if (!displayReady)
    {
        Serial.println("panel init failed");
    }
    display_.show(messageScreen("STARTING", ""));

    const std::optional<Settings> settings = provisionDevice(
        settingsStore_,
        [this](const char* accessPointName)
        {
            display_.show(setupScreen(accessPointName));
            startSetupAudio();
        },
        [this]()
        {
            const int steps = takeBrightnessSteps();
            if (steps != 0)
            {
                display_.adjustBrightness(steps);
                display_.refresh();
            }
        });
    stopSetupAudio();
    if (!settings)
    {
        Serial.println("setup incomplete, restarting");
        display_.show(messageScreen("NOT SET UP", "restarting"));
        delay(RESTART_DELAY_MS);
        saveRestartCause(RestartCause::SetupIncomplete);
        ESP.restart();
        return;
    }

    Serial.printf("search area: %.4f, %.4f, %d nm\r\n", settings->lat, settings->lon,
                  settings->radiusNm);

    configSync_.emplace(REMOTE_CONFIG_URL, CONFIG_TIMING, http_, systemClock_, configStorage_);
    logConfigInUse(configSync_->config());
    display_.apply(configSync_->config());

    const TrackerConfig trackerConfig{
        settings->lat, settings->lon, settings->radiusNm, {Provider::AdsbFi, Provider::AdsbLol}};
    tracker_.emplace(trackerConfig, http_, systemClock_);
    startNormalAudio();
    display_.show(idleScreen(toDisplayText(configSync_->config().idleText)));
    startFirmwareUpdates(displayReady);
    startTelemetry();
}

void FlightDisplayApp::tick()
{
    if (!tracker_)
    {
        return;
    }

    display_.adjustBrightness(takeBrightnessSteps());
    const int progress = firmwareUpdateProgress();
    if (progress != OTA_IDLE)
    {
        if (progress == OTA_VERIFYING)
        {
            display_.showUpdate("CHECKING IMAGE", "VERIFY", 100);
        }
        else if (progress == OTA_RESTARTING)
        {
            display_.showUpdate("UPDATE READY", "RESTART", 100);
        }
        else
        {
            display_.showUpdate("SYNCING", std::to_string(progress) + "%", progress);
        }
        delay(40);
        return;
    }

    statusMonitor_.update();
    expireFirmwareTrial();

    if (resetButton_.wasHeld())
    {
        restartIntoSetup(settingsStore_, resetButton_);
    }

    if (WiFi.status() != WL_CONNECTED)
    {
        display_.show(messageScreen("CONNECTING", "to wifi"));
    }

    if (ensureWifiConnected())
    {
        syncConfig();
        pollFlights();
    }

    display_.refresh();
    delay(LOOP_DELAY_MS);
}

void FlightDisplayApp::syncConfig()
{
    const ConfigSyncResult result = configSync_->update();
    logConfigResult(result, configSync_->config());

    if (result.status == ConfigSyncStatus::Updated)
    {
        display_.apply(configSync_->config());
    }
}

void FlightDisplayApp::pollFlights()
{
    const PollResult result = tracker_->update();
    if (result.status != PollStatus::NotDue)
    {
        const bool fetched = result.status != PollStatus::RequestFailed;
        countFetch(fetched, result.httpStatus);
        if (fetched)
        {
            confirmFirmware();
        }
    }
    logPollResult(result);
    display_.showPoll(result);
}
