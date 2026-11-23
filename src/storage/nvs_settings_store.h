#pragma once

#include <optional>

#include "device_settings.h"

class NvsSettingsStore
{
public:
    std::optional<Settings> load() const;
    void save(const Settings& settings);

    void requestSetup();
    bool consumeSetupRequest();
};
