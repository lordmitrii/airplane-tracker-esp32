#pragma once

#include <cstdint>
#include <string>

#include "flight_screen.h"
#include "flight_tracker.h"

class DisplayModel
{
public:
    explicit DisplayModel(const Layout& layout = {}) : layout_(layout) {}

    void show(const Screen& screen, uint32_t nowMs);
    void onPoll(const PollResult& result, const std::string& idleText, uint32_t nowMs);

    const Screen& screen() const;
    uint32_t elapsedMs(uint32_t nowMs) const;

private:
    Layout layout_;
    Screen screen_;
    uint32_t shownAtMs_ = 0;
    int failedPolls_ = 0;
};
