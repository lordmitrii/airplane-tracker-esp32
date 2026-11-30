#pragma once

#include <optional>
#include <string>

class ConfigStorage
{
public:
    virtual ~ConfigStorage() = default;

    virtual std::optional<std::string> load() = 0;
    virtual void save(const std::string& json) = 0;
};
