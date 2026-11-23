#pragma once

#include <cstdint>

#include "clock.h"
#include "long_press_detector.h"

class ResetButton
{
public:
    ResetButton(uint8_t pin, uint32_t holdMs, const Clock& clock);

    void begin();
    bool wasHeld();
    void waitUntilReleased(uint32_t timeoutMs) const;

private:
    bool isPressed() const;

    uint8_t pin_;
    const Clock& clock_;
    LongPressDetector detector_;
};
