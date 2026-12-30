#include "app/restart_into_setup.h"

#include <Arduino.h>

#include <string>

#include "ota/firmware_updates.h"
#include "telemetry/health.h"

namespace
{
    constexpr uint32_t POLL_MS = 20;
    constexpr uint32_t FEEDBACK_DELAY_MS = 300;
    constexpr uint32_t RELEASE_TIMEOUT_MS = 10000;
    constexpr uint32_t RESTART_NOTICE_MS = 1000;

    struct Watched
    {
        NvsSettingsStore& store;
        ResetButton& button;
        FlightDisplay& display;
    };

    void showHoldProgress(const Watched& watched)
    {
        const uint32_t heldMs = watched.button.heldMs();
        const uint32_t holdMs = watched.button.holdMs();
        if (heldMs < FEEDBACK_DELAY_MS || heldMs >= holdMs)
        {
            return;
        }
        const uint32_t secondsLeft = (holdMs - heldMs + 999) / 1000;
        watched.display.showUpdate("HOLD FOR SETUP", std::to_string(secondsLeft) + "s",
                                   heldMs * 100 / holdMs);
    }

    [[noreturn]] void restartIntoSetup(const Watched& watched)
    {
        Serial.println("setup button held: release it to restart into setup");
        watched.store.requestSetup();

        const uint32_t startMs = millis();
        while (watched.button.isPressed() && millis() - startMs < RELEASE_TIMEOUT_MS)
        {
            watched.display.showUpdate("SETUP MODE", "RELEASE", 100);
            delay(POLL_MS);
        }
        watched.display.showUpdate("SETUP MODE", "RESTART", 100);
        delay(RESTART_NOTICE_MS);
        saveRestartCause(RestartCause::ResetButton);
        ESP.restart();
        while (true)
        {
        }
    }

    void buttonTask(void* argument)
    {
        const Watched& watched = *static_cast<Watched*>(argument);
        for (;;)
        {
            if (firmwareUpdateProgress() == OTA_IDLE)
            {
                if (watched.button.wasHeld())
                {
                    restartIntoSetup(watched);
                }
                showHoldProgress(watched);
            }
            delay(POLL_MS);
        }
    }
}  // namespace

void watchSetupButton(NvsSettingsStore& store, ResetButton& button, FlightDisplay& display)
{
    static Watched watched{store, button, display};
    if (xTaskCreate(buttonTask, "setup-button", 4096, &watched, 2, nullptr) != pdPASS)
    {
        Serial.println("button: could not start the task");
    }
}
