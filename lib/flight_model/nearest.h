#pragma once

#include <optional>
#include <vector>

#include "aircraft.h"

std::optional<Aircraft> pickAircraft(const std::vector<Aircraft> &aircraft,
                                     double lat, double lon);
