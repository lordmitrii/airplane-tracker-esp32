#include "display/flight_display.h"

#include <Arduino.h>
#include <Preferences.h>
#include <algorithm>

namespace
{
    constexpr char NVS_NAMESPACE[] = "display";
    constexpr char BRIGHTNESS_KEY[] = "brightness";
    constexpr uint32_t SAVE_DELAY_MS = 2000;
    constexpr uint32_t FRAME_MS = 30;
    constexpr uint32_t UPDATE_SCREEN_MS = 500;
}  // namespace

bool FlightDisplay::begin()
{
    if (!panel_.begin())
    {
        return false;
    }
    Preferences preferences;
    if (preferences.begin(NVS_NAMESPACE, false))
    {
        manualBrightness_ = preferences.getInt(BRIGHTNESS_KEY, -1);
    }
    panel_.setBrightness(manualBrightness_ < 0 ? config_.brightness : manualBrightness_);
    if (xTaskCreate(animate, "display", 4096, this, 1, nullptr) != pdPASS)
    {
        Serial.println("display: could not start the animation task");
    }
    return true;
}

void FlightDisplay::animate(void* display)
{
    for (;;)
    {
        static_cast<FlightDisplay*>(display)->render();
        delay(FRAME_MS);
    }
}

void FlightDisplay::apply(const RemoteConfig& config)
{
    const std::lock_guard lock(mutex_);
    config_ = config;
    panel_.setBrightness(manualBrightness_ < 0 ? config_.brightness : manualBrightness_);
}

void FlightDisplay::adjustBrightness(int steps)
{
    if (steps == 0)
    {
        return;
    }
    const std::lock_guard lock(mutex_);
    const int current = manualBrightness_ < 0 ? config_.brightness : manualBrightness_;
    manualBrightness_ = std::clamp(current + std::clamp(steps, -20, 20) * 5, 5, 100);
    panel_.setBrightness(manualBrightness_);
    brightnessUnsaved_ = true;
    brightnessChangedMs_ = millis();
}

void FlightDisplay::saveBrightness()
{
    if (!brightnessUnsaved_ || millis() - brightnessChangedMs_ < SAVE_DELAY_MS)
    {
        return;
    }
    brightnessUnsaved_ = false;
    Preferences preferences;
    if (preferences.begin(NVS_NAMESPACE, false))
    {
        preferences.putInt(BRIGHTNESS_KEY, manualBrightness_);
    }
}

void FlightDisplay::show(const Screen& screen)
{
    const std::lock_guard lock(mutex_);
    model_.show(screen, millis());
    refresh();
}

void FlightDisplay::showPoll(const PollResult& result)
{
    const std::lock_guard lock(mutex_);
    model_.onPoll(result, toDisplayText(config_.idleText), millis());
}

void FlightDisplay::showUpdate(const char* phase, const std::string& value, int percent)
{
    const std::lock_guard lock(mutex_);
    updateShown_ = true;
    updateShownMs_ = millis();
    panel_.renderUpdate(phase, value, percent, config_.accentColor);
}

void FlightDisplay::refresh()
{
    const std::lock_guard lock(mutex_);
    saveBrightness();
    render();
}

void FlightDisplay::render()
{
    const std::lock_guard lock(mutex_);
    if (updateShown_ && millis() - updateShownMs_ < UPDATE_SCREEN_MS)
    {
        return;
    }
    updateShown_ = false;
    panel_.render(model_.screen(), config_.accentColor, model_.elapsedMs(millis()));
}
