#include "net/provisioning.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>

#include <string>

#include "net/portal_page.h"
#include "setup_policy.h"

namespace
{
    constexpr const char* ACCESS_POINT_NAME = "You are 30 LOL";
    constexpr uint32_t PORTAL_TIMEOUT_SECONDS = 180;
    constexpr uint32_t CONNECT_TIMEOUT_SECONDS = 20;
    constexpr int FIELD_LENGTH = 16;
    constexpr int LATITUDE_FIELD_LENGTH = 32;
    constexpr const char* COORDINATE_KEYBOARD =
        "inputmode=\"text\" autocapitalize=\"none\" autocorrect=\"off\" spellcheck=\"false\"";
    constexpr const char* INTEGER_KEYBOARD = "inputmode=\"numeric\"";
    constexpr const char* KEEP_CURRENT_HINT = " placeholder=\"leave blank to keep the current one\"";

    bool isBlank(const char* text)
    {
        return std::string(text).find_first_not_of(" \t\r\n") == std::string::npos;
    }

    std::optional<Settings> runPortal(NvsSettingsStore& store, WiFiManager& wifiManager,
                                      const std::optional<Settings>& saved,
                                      const PortalListener& onPortalOpen,
                                      const std::function<void()>& onPortalTick)
    {
        const bool hasSavedLocation = saved.has_value();
        const std::string hint = hasSavedLocation ? KEEP_CURRENT_HINT : "";
        const std::string coordinateAttributes = std::string(COORDINATE_KEYBOARD) + hint;
        const std::string radiusAttributes = std::string(INTEGER_KEYBOARD) + hint;
        const std::string radiusDefault = hasSavedLocation ? "" : std::to_string(DEFAULT_RADIUS_NM);

        WiFiManagerParameter introText(locationIntroHtml());
        WiFiManagerParameter latitudeField("lat", "Latitude, for example 51.5074", "",
                                           LATITUDE_FIELD_LENGTH, coordinateAttributes.c_str());
        WiFiManagerParameter longitudeField("lon", "Longitude, for example -0.1278", "",
                                            FIELD_LENGTH, coordinateAttributes.c_str());
        WiFiManagerParameter radiusField("radius", "How far around it, in nautical miles (1 to 250)",
                                         radiusDefault.c_str(), FIELD_LENGTH,
                                         radiusAttributes.c_str());

        bool portalSaved = false;
        applyPortalTheme(wifiManager, hasSavedLocation);
        wifiManager.setDebugOutput(false);
        wifiManager.setConnectTimeout(CONNECT_TIMEOUT_SECONDS);
        wifiManager.setConfigPortalTimeout(PORTAL_TIMEOUT_SECONDS);
        wifiManager.setConfigPortalBlocking(false);
        wifiManager.setSaveConfigCallback([&portalSaved] { portalSaved = true; });
        wifiManager.setAPCallback(
            [&onPortalOpen](WiFiManager*)
            {
                Serial.printf("setup portal open: join %s\r\n", ACCESS_POINT_NAME);
                onPortalOpen(ACCESS_POINT_NAME);
            });
        wifiManager.addParameter(&introText);
        wifiManager.addParameter(&latitudeField);
        wifiManager.addParameter(&longitudeField);
        wifiManager.addParameter(&radiusField);

        bool connected = wifiManager.startConfigPortal(ACCESS_POINT_NAME);
        while (!connected && wifiManager.getConfigPortalActive())
        {
            onPortalTick();
            connected = wifiManager.process();
            delay(10);
        }
        if (!connected || !portalSaved)
        {
            Serial.println("setup was not completed");
            return saved;
        }

        const bool leftBlank = isBlank(latitudeField.getValue()) &&
                               isBlank(longitudeField.getValue()) &&
                               isBlank(radiusField.getValue());
        if (saved && leftBlank)
        {
            return saved;
        }

        const auto entered = parseSettings(latitudeField.getValue(), longitudeField.getValue(),
                                           radiusField.getValue());
        if (!entered)
        {
            Serial.println("the location entered was not valid");
            return saved;
        }

        store.save(*entered);
        return entered;
    }
}  // namespace

std::optional<Settings> provisionDevice(NvsSettingsStore& store, const PortalListener& onPortalOpen,
                                        const std::function<void()>& onPortalTick)
{
    const std::optional<Settings> saved = store.load();
    const bool setupRequested = store.consumeSetupRequest();

    WiFi.mode(WIFI_STA);
    WiFiManager wifiManager;
    if (!shouldOpenPortal(saved.has_value(), wifiManager.getWiFiIsSaved(), setupRequested))
    {
        return saved;
    }
    return runPortal(store, wifiManager, saved, onPortalOpen, onPortalTick);
}
