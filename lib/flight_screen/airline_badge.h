#pragma once

#include <cstdint>
#include <string>

struct Airline
{
    std::string name;
    std::string code;
    uint32_t background;
    uint32_t foreground;
};

Airline airlineFor(const std::string& callsign);
