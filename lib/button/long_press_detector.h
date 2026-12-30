#pragma once

#include <cstdint>

class LongPressDetector
{
public:
    explicit LongPressDetector(uint32_t holdMs);

    bool update(bool pressed, uint32_t nowMs);
    uint32_t heldMs(uint32_t nowMs) const;

private:
    uint32_t holdMs_;
    uint32_t pressedAtMs_ = 0;
    bool wasPressed_ = false;
    bool hasFired_ = false;
};
