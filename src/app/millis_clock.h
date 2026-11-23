#pragma once

#include <Arduino.h>

#include "clock.h"

class MillisClock : public Clock
{
public:
    uint32_t nowMs() const override
    {
        return millis();
    }
};
