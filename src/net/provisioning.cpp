#include "net/provisioning.h"

#include <Arduino.h>
#include <WiFiManager.h>

#include <cstdio>
#include <string>

namespace
{
    constexpr const char* ACCESS_POINT_NAME = "Mohit Is 30 LOL";
    constexpr uint32_t PORTAL_TIMEOUT_SECONDS = 180;
    constexpr uint32_t CONNECT_TIMEOUT_SECONDS = 20;
    constexpr int FIELD_LENGTH = 16;
    constexpr const char* DECIMAL_KEYBOARD = "inputmode=\"decimal\"";
    constexpr const char* INTEGER_KEYBOARD = "inputmode=\"numeric\"";

    std::string toText(double coordinate)
    {
        char text[24];
        std::snprintf(text, sizeof(text), "%.6f", coordinate);
        return text;
    }

    std::string toText(int number)
    {
        return std::to_string(number);
    }
}  // namespace

std::optional<Settings> provisionDevice(NvsSettingsStore& store)
{
    const std::optional<Settings> saved = store.load();
    const std::string latitude = saved ? toText(saved->lat) : "";
    const std::string longitude = saved ? toText(saved->lon) : "";
    const std::string radius = toText(saved ? saved->radiusNm : DEFAULT_RADIUS_NM);

    WiFiManagerParameter latitudeField("lat", "Latitude, for example 51.5074", latitude.c_str(),
                                       FIELD_LENGTH, DECIMAL_KEYBOARD);
    WiFiManagerParameter longitudeField("lon", "Longitude, for example -0.1278",
                                        longitude.c_str(), FIELD_LENGTH, DECIMAL_KEYBOARD);
    WiFiManagerParameter radiusField("radius", "Search radius in nautical miles (1 to 250)",
                                     radius.c_str(), FIELD_LENGTH, INTEGER_KEYBOARD);

    bool portalSaved = false;
    WiFiManager wifiManager;
    wifiManager.setDebugOutput(false);
    wifiManager.setConnectTimeout(CONNECT_TIMEOUT_SECONDS);
    wifiManager.setConfigPortalTimeout(PORTAL_TIMEOUT_SECONDS);
    wifiManager.setSaveConfigCallback([&portalSaved] { portalSaved = true; });
    wifiManager.setAPCallback([](WiFiManager*)
                              { Serial.printf("setup portal open: join %s\r\n", ACCESS_POINT_NAME); });
    wifiManager.addParameter(&latitudeField);
    wifiManager.addParameter(&longitudeField);
    wifiManager.addParameter(&radiusField);

    const bool connected = saved ? wifiManager.autoConnect(ACCESS_POINT_NAME)
                                 : wifiManager.startConfigPortal(ACCESS_POINT_NAME);
    if (!connected)
    {
        Serial.println("wifi setup was not completed");
        return std::nullopt;
    }
    if (!portalSaved)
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
