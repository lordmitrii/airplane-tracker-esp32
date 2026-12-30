#include "app/reset_button.h"

#include <Arduino.h>

ResetButton::ResetButton(uint8_t pin, uint32_t holdMs, const Clock& clock)
    : pin_(pin), clock_(clock), holdMs_(holdMs), detector_(holdMs)
{
}

void ResetButton::begin()
{
    pinMode(pin_, INPUT_PULLUP);
}

bool ResetButton::wasHeld()
{
    return detector_.update(isPressed(), clock_.nowMs());
}

uint32_t ResetButton::heldMs() const
{
    return detector_.heldMs(clock_.nowMs());
}

uint32_t ResetButton::holdMs() const
{
    return holdMs_;
}

bool ResetButton::isPressed() const
{
    return digitalRead(pin_) == LOW;
}
