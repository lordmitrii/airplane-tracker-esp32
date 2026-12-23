#pragma once

#include <string>

struct Aircraft
{
    std::string callsign;
    std::string type;
    int altitudeFt;
    bool onGround;
    double lat;
    double lon;
    std::string description;
    int verticalRateFpm;
    std::string category;
    bool military;
};
