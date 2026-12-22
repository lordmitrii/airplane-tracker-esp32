#include "display/flight_display.h"

#include <Arduino.h>
#include <algorithm>

bool FlightDisplay::begin()
{
    if (!panel_.begin())
    {
        return false;
    }
    panel_.setBrightness(config_.brightness);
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
    panel_.render(model_.screen(), config_.accentColor, model_.elapsedMs(millis()));
}
