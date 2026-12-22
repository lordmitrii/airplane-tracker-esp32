#include "display/flight_display.h"

#include <Arduino.h>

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
    panel_.setBrightness(config_.brightness);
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

void FlightDisplay::refresh()
{
    panel_.render(model_.screen(), config_.accentColor, model_.elapsedMs(millis()));
}
