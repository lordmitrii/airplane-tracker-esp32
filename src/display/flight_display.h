#pragma once

#include "display/led_panel.h"
#include "display_model.h"
#include "flight_screen.h"
#include "flight_tracker.h"
#include "remote_config.h"

class FlightDisplay
{
public:
    bool begin();
    void apply(const RemoteConfig& config);

    void show(const Screen& screen);
    void showPoll(const PollResult& result);
    void showOverlay(const Screen& screen);
    void refresh();

private:
    LedPanel panel_;
    DisplayModel model_;
    RemoteConfig config_ = defaultRemoteConfig();
};
