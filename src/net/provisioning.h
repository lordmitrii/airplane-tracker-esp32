#pragma once

#include <functional>
#include <optional>

#include "device_settings.h"
#include "storage/nvs_settings_store.h"

using PortalListener = std::function<void(const char* accessPointName)>;

std::optional<Settings> provisionDevice(NvsSettingsStore& store, const PortalListener& onPortalOpen,
                                        const std::function<void()>& onPortalTick);
