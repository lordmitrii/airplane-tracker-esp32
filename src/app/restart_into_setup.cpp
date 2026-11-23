#include "app/restart_into_setup.h"

#include <Arduino.h>

namespace
{
    constexpr uint32_t RELEASE_TIMEOUT_MS = 10000;
}  // namespace

void restartIntoSetup(NvsSettingsStore& store, const ResetButton& button)
{
    Serial.println("setup button held: release it to restart into setup");
    store.requestSetup();

    button.waitUntilReleased(RELEASE_TIMEOUT_MS);
    ESP.restart();
    while (true)
    {
    }
}
