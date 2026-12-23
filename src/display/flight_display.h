#pragma once

#include <mutex>

#include "display/led_panel.h"
#include "display_model.h"
#include "flight_screen.h"
#include "flight_tracker.h"
#include "panel_layout.h"
#include "remote_config.h"

class FlightDisplay
{
public:
    bool begin();
    void apply(const RemoteConfig& config);
    void adjustBrightness(int steps);

    void show(const Screen& screen);
    void showPoll(const PollResult& result);
    void showUpdate(const char* phase, const std::string& value, int percent);
    void refresh();

private:
    static void animate(void* display);
    void render();
    void saveBrightness();

    std::recursive_mutex mutex_;
    uint32_t updateShownMs_ = 0;
    bool updateShown_ = false;
    LedPanel panel_;
    DisplayModel model_{panelLayout()};
    RemoteConfig config_ = defaultRemoteConfig();
    int manualBrightness_ = -1;
    bool brightnessUnsaved_ = false;
    uint32_t brightnessChangedMs_ = 0;
};
