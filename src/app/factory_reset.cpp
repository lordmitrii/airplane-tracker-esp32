#include "app/factory_reset.h"

#include <Arduino.h>
#include <WiFi.h>

namespace
{
    constexpr uint32_t RELEASE_TIMEOUT_MS = 10000;
}  // namespace

void factoryReset(NvsSettingsStore& store, const ResetButton& button)
{
    Serial.println("reset button held: erasing settings and wifi, release it to restart");
    store.clear();
    WiFi.disconnect(true, true);

    button.waitUntilReleased(RELEASE_TIMEOUT_MS);
    ESP.restart();
    while (true)
    {
    }
}
