#include "storage/nvs_config_storage.h"

#include <Preferences.h>

namespace
{
    constexpr const char* NAMESPACE = "flightdisplay";
    constexpr const char* CONFIG_KEY = "remotecfg";
    constexpr bool READ_ONLY = true;
    constexpr bool READ_WRITE = false;
}  // namespace

std::optional<std::string> NvsConfigStorage::load()
{
    Preferences preferences;
    if (!preferences.begin(NAMESPACE, READ_ONLY))
    {
        return std::nullopt;
    }

    const String saved = preferences.getString(CONFIG_KEY, "");
    preferences.end();

    if (saved.isEmpty())
    {
        return std::nullopt;
    }
    return std::string(saved.c_str(), saved.length());
}

void NvsConfigStorage::save(const std::string& json)
{
    Preferences preferences;
    preferences.begin(NAMESPACE, READ_WRITE);
    preferences.putString(CONFIG_KEY, json.c_str());
    preferences.end();
}
