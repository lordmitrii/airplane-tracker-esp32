#pragma once

#include <optional>
#include <vector>

#include "aircraft.h"
#include "byte_source.h"

std::optional<std::vector<Aircraft>> parseAircraft(ByteSource& json);
