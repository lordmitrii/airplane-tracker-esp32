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
    uint32_t heldMs() const;
    uint32_t holdMs() const;
    bool isPressed() const;

private:

    uint8_t pin_;
    const Clock& clock_;
    uint32_t holdMs_;
    LongPressDetector detector_;
};
