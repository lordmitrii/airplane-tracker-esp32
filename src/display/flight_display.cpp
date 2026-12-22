#include "display/flight_display.h"

#include <Arduino.h>
#include <Preferences.h>
#include <algorithm>

namespace
{
    constexpr char NVS_NAMESPACE[] = "display";
    constexpr char BRIGHTNESS_KEY[] = "brightness";
    constexpr uint32_t SAVE_DELAY_MS = 2000;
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
    return true;
}

void FlightDisplay::apply(const RemoteConfig& config)
{
    config_ = config;
    panel_.setBrightness(manualBrightness_ < 0 ? config_.brightness : manualBrightness_);
}

void FlightDisplay::adjustBrightness(int steps)
{
    if (steps == 0)
    {
        return;
    }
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
    model_.show(screen, millis());
    refresh();
}

void FlightDisplay::showPoll(const PollResult& result)
{
    model_.onPoll(result, toDisplayText(config_.idleText), millis());
}

void FlightDisplay::showUpdate(const char* phase, const std::string& value, int percent)
{
    panel_.renderUpdate(phase, value, percent, config_.accentColor);
}

void FlightDisplay::refresh()
{
    saveBrightness();
    panel_.render(model_.screen(), config_.accentColor, model_.elapsedMs(millis()));
}
