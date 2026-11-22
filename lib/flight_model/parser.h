#pragma once

#include <string>
#include <vector>

#include "aircraft.h"

std::vector<Aircraft> parseAircraft(const std::string& json);
