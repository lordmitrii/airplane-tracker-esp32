#include "net/portal_page.h"

#include <WiFiManager.h>

#include <string>

#include "device_settings.h"
#include "net/bvb_crest.h"

extern "C" const char portalCss[] asm("_binary_src_net_portal_portal_css_start");
extern "C" const char portalJs[] asm("_binary_src_net_portal_portal_js_start");
extern "C" const char locationIntro[] asm("_binary_src_net_portal_location_intro_html_start");

namespace
{
    constexpr const char* PAGE_TITLE = "Happy Birthday";

    std::string buildPageHead(bool hasSavedLocation)
    {
        const std::string limits = "var limits={maxLatitude:" +
                                   std::to_string(static_cast<int>(MAX_LATITUDE)) +
                                   ",maxLongitude:" +
                                   std::to_string(static_cast<int>(MAX_LONGITUDE)) +
                                   ",minRadius:" + std::to_string(MIN_RADIUS_NM) +
                                   ",maxRadius:" + std::to_string(MAX_RADIUS_NM) + "};";
        const std::string saved =
            std::string("var hasSavedLocation=") + (hasSavedLocation ? "true" : "false") + ";";
        const std::string crest = std::string("var crestUrl='") + BVB_CREST_DATA_URI + "';";

        return std::string("<style>") + portalCss + "</style><script>" + limits + saved + crest +
               portalJs + "</script>";
    }
}  // namespace

void applyPortalTheme(WiFiManager& wifiManager, bool hasSavedLocation)
{
    static std::string pageHead;
    pageHead = buildPageHead(hasSavedLocation);
    const char* menu[] = {"wifi"};

    wifiManager.setTitle(PAGE_TITLE);
    wifiManager.setDarkMode(true);
    wifiManager.setCustomHeadElement(pageHead.c_str());
    wifiManager.setMenu(menu, 1);
    wifiManager.setShowInfoErase(false);
    wifiManager.setShowInfoUpdate(false);
}

const char* locationIntroHtml()
{
    return locationIntro;
}
