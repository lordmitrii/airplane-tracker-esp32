#include "app/reset_button.h"

#include <Arduino.h>

namespace
{
    constexpr uint32_t RELEASE_POLL_MS = 20;
}  // namespace

ResetButton::ResetButton(uint8_t pin, uint32_t holdMs, const Clock& clock)
    : pin_(pin), clock_(clock), detector_(holdMs)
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

void ResetButton::waitUntilReleased(uint32_t timeoutMs) const
{
    const uint32_t startMs = clock_.nowMs();
    while (isPressed() && clock_.nowMs() - startMs < timeoutMs)
    {
        delay(RELEASE_POLL_MS);
    }
}

bool ResetButton::isPressed() const
{
    return digitalRead(pin_) == LOW;
}
