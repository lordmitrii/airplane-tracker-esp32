#include "long_press_detector.h"

LongPressDetector::LongPressDetector(uint32_t holdMs) : holdMs_(holdMs) {}

bool LongPressDetector::update(bool pressed, uint32_t nowMs)
{
    if (!pressed)
    {
        wasPressed_ = false;
        hasFired_ = false;
        return false;
    }

    if (!wasPressed_)
    {
        wasPressed_ = true;
        pressedAtMs_ = nowMs;
    }

    if (hasFired_ || nowMs - pressedAtMs_ < holdMs_)
    {
        return false;
    }

    hasFired_ = true;
    return true;
}

uint32_t LongPressDetector::heldMs(uint32_t nowMs) const
{
    return wasPressed_ ? nowMs - pressedAtMs_ : 0;
}
