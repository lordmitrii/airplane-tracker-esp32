#include "storage/nvs_settings_store.h"

#include <Preferences.h>

#include <cmath>

namespace
{
    constexpr const char* NAMESPACE = "flightdisplay";
    constexpr const char* LAT_KEY = "lat";
    constexpr const char* LON_KEY = "lon";
    constexpr const char* RADIUS_KEY = "radius";
    constexpr const char* SETUP_REQUESTED_KEY = "setup";
    constexpr bool READ_ONLY = true;
    constexpr bool READ_WRITE = false;
}  // namespace

std::optional<Settings> NvsSettingsStore::load() const
{
    Preferences preferences;
    if (!preferences.begin(NAMESPACE, READ_ONLY))
    {
        return std::nullopt;
    }

    const Settings settings{preferences.getDouble(LAT_KEY, std::nan("")),
                            preferences.getDouble(LON_KEY, std::nan("")),
                            preferences.getInt(RADIUS_KEY, 0)};
    preferences.end();

    if (!isValid(settings))
    {
        return std::nullopt;
    }
    return settings;
}

void NvsSettingsStore::save(const Settings& settings)
{
    Preferences preferences;
    preferences.begin(NAMESPACE, READ_WRITE);
    preferences.putDouble(LAT_KEY, settings.lat);
    preferences.putDouble(LON_KEY, settings.lon);
    preferences.putInt(RADIUS_KEY, settings.radiusNm);
    preferences.end();
}

void NvsSettingsStore::requestSetup()
{
    Preferences preferences;
    preferences.begin(NAMESPACE, READ_WRITE);
    preferences.putBool(SETUP_REQUESTED_KEY, true);
    preferences.end();
}

bool NvsSettingsStore::consumeSetupRequest()
{
    Preferences preferences;
    preferences.begin(NAMESPACE, READ_WRITE);
    const bool requested = preferences.getBool(SETUP_REQUESTED_KEY, false);
    if (requested)
    {
        preferences.putBool(SETUP_REQUESTED_KEY, false);
    }
    preferences.end();
    return requested;
}
