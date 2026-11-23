#pragma once

#include <cstdint>

void logResetReason();

class StatusMonitor
{
public:
    explicit StatusMonitor(uint32_t intervalMs);

    void update();

private:
    uint32_t intervalMs_;
    uint32_t lastLogMs_ = 0;
};
