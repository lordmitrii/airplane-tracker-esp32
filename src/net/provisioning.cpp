#include "net/provisioning.h"

#include <Arduino.h>
#include <WiFiManager.h>

#include "net/bvb_crest.h"

#include <cstdio>
#include <string>

namespace
{
    constexpr const char* ACCESS_POINT_NAME = "You are 30 LOL";
    constexpr uint32_t PORTAL_TIMEOUT_SECONDS = 180;
    constexpr uint32_t CONNECT_TIMEOUT_SECONDS = 20;
    constexpr int FIELD_LENGTH = 16;
    constexpr int LATITUDE_FIELD_LENGTH = 32;
    constexpr const char* DECIMAL_KEYBOARD = "inputmode=\"decimal\"";
    constexpr const char* INTEGER_KEYBOARD = "inputmode=\"numeric\"";

    constexpr const char* PAGE_TITLE = "Happy Birthday";
    constexpr const char* PAGE_HEAD =
        "<style>"
        "body{background:#000}"
        "button,input[type=submit]{background:#fde100!important;color:#000!important;font-weight:bold}"
        "h1,h3,a{color:#fde100}"
        "</style>"
        "<script>"
        "document.addEventListener('DOMContentLoaded',function(){"
        "document.querySelectorAll('.msg').forEach(function(message){"
        "if(message.textContent.trim()==='No AP set')message.textContent='No Wi-Fi saved yet';"
        "});"
        "var cake='"
        R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="30" height="30" style="vertical-align:middle">)"
        R"(<rect x="3" y="13" width="18" height="8" rx="2" fill="#fde100"/>)"
        R"(<rect x="3" y="11.5" width="18" height="3.5" rx="1.75" fill="#fff"/>)"
        R"(<rect x="11" y="6" width="2" height="5.5" fill="#fff"/>)"
        R"(<path d="M12 1.5c1.7 1.9 1.7 3.3 0 4.5-1.7-1.2-1.7-2.6 0-4.5z" fill="#ff8a00"/>)"
        R"(<rect x="2" y="21" width="20" height="1.5" rx=".75" fill="#fff"/></svg>)"
        "';"
        "var badge='"
        R"(<img alt="BVB" height="36" style="vertical-align:middle" src=")" BVB_CREST_DATA_URI R"(">)"
        "';"
        "var heading=document.querySelector('h1');"
        "if(heading){heading.insertAdjacentHTML('afterbegin',cake+' ');heading.insertAdjacentHTML('beforeend',' '+badge);}"
        R"js(
var savedMessage=Array.prototype.find.call(document.querySelectorAll('.msg'),function(message){
  return /Saving Credentials/i.test(message.textContent);
});
if(savedMessage){
  savedMessage.innerHTML='<strong>Saved!</strong><br>The tracker is joining your Wi-Fi. This takes about 20 seconds.';
  setTimeout(function(){
    var controller=new AbortController();
    setTimeout(function(){controller.abort();},5000);
    fetch('/',{cache:'no-store',signal:controller.signal}).then(function(){
      savedMessage.innerHTML='<strong>Could not join that Wi-Fi.</strong><br>Check the password and <a href="/wifi">try again</a>.';
    }).catch(function(){
      savedMessage.innerHTML='<strong>Connected!</strong><br>This setup network has closed, so the tracker has joined your Wi-Fi. You can close this page.';
    });
  },25000);
}
var findButton=document.getElementById('find-location');
var hint=document.getElementById('find-location-hint');
if(findButton){
  findButton.addEventListener('click',function(){
    var agent=navigator.userAgent;
    var mapsLink=/iPhone|iPad|iPod/.test(agent)?'maps://':/Android/.test(agent)?'geo:0,0?q=':'';
    if(!mapsLink){hint.textContent='Open the Maps app on your phone, touch and hold your location, and copy the coordinates.';return;}
    window.location.href=mapsLink;
  });
}
var latitude=document.getElementById('lat');
var longitude=document.getElementById('lon');
if(latitude&&longitude){
  latitude.addEventListener('input',function(){
    var pair=latitude.value.match(/^\s*(-?\d+(?:\.\d+)?)\s*,\s*(-?\d+(?:\.\d+)?)\s*$/);
    if(pair){latitude.value=pair[1];longitude.value=pair[2];}
  });
}
)js"
        "});"
        "</script>";
    constexpr const char* LOCATION_INTRO =
        "<h3>Where should the tracker cover?</h3>"
        "<button type='button' id='find-location'>Find my location in Maps</button>"
        "<p id='find-location-hint'>In Maps, touch and hold your location, copy the coordinates, "
        "then come back and paste them into Latitude.</p>"
        "<p>Or type the coordinates of the area to watch.</p>";

    void applyBranding(WiFiManager& wifiManager)
    {
        const char* menu[] = {"wifi"};
        wifiManager.setTitle(PAGE_TITLE);
        wifiManager.setDarkMode(true);
        wifiManager.setCustomHeadElement(PAGE_HEAD);
        wifiManager.setMenu(menu, 1);
        wifiManager.setShowInfoErase(false);
        wifiManager.setShowInfoUpdate(false);
        wifiManager.setShowPassword(true);
    }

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

    WiFiManagerParameter introText(LOCATION_INTRO);
    WiFiManagerParameter latitudeField("lat", "Latitude, for example 51.5074", latitude.c_str(),
                                       LATITUDE_FIELD_LENGTH, DECIMAL_KEYBOARD);
    WiFiManagerParameter longitudeField("lon", "Longitude, for example -0.1278",
                                        longitude.c_str(), FIELD_LENGTH, DECIMAL_KEYBOARD);
    WiFiManagerParameter radiusField("radius", "How far around it, in nautical miles (1 to 250)",
                                     radius.c_str(), FIELD_LENGTH, INTEGER_KEYBOARD);

    bool portalSaved = false;
    WiFiManager wifiManager;
    applyBranding(wifiManager);
    wifiManager.setDebugOutput(false);
    wifiManager.setConnectTimeout(CONNECT_TIMEOUT_SECONDS);
    wifiManager.setConfigPortalTimeout(PORTAL_TIMEOUT_SECONDS);
    wifiManager.setSaveConfigCallback([&portalSaved] { portalSaved = true; });
    wifiManager.setAPCallback([](WiFiManager*)
                              { Serial.printf("setup portal open: join %s\r\n", ACCESS_POINT_NAME); });
    wifiManager.addParameter(&introText);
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
