#pragma once

#include <cstdint>

class Clock
{
public:
    virtual ~Clock() = default;

    virtual uint32_t nowMs() const = 0;
};
