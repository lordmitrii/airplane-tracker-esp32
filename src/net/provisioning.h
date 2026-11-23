#pragma once

#include <optional>

#include "device_settings.h"
#include "storage/nvs_settings_store.h"

std::optional<Settings> provisionDevice(NvsSettingsStore& store);
