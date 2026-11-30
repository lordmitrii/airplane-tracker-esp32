#pragma once

#include "config_storage.h"

class NvsConfigStorage : public ConfigStorage
{
public:
    std::optional<std::string> load() override;
    void save(const std::string& json) override;
};
