#pragma once

#include <WiFiManager.h>

#include "Theme.h"
#include "Lang.h"

namespace WiFiManagerHelpers
{
    constexpr const char* WiFiManagerName = "MicroRadar-Setup";

    static void ConfigureWiFiManager(WiFiManager& wm, LGFX& tft)
    {
        wm.setTitle("Micro Radar - Setup WiFi");
        wm.setCustomHeadElement("<style>body{background:#111;color:#00ff00;font-family:monospace;} div:has(> a){background:#00ff00;} a:hover{color:#111;}</style>");

        wm.setAPCallback([&tft](WiFiManager* wifiManager) {
            tft.fillScreen(Theme::Background());
            tft.setTextColor(Theme::Foreground());

            const int lineHeight = tft.fontHeight() + 10;
            tft.drawCenterString(Lang::T(Lang::SETUP), tft.width() / 2, tft.height() / 2 - lineHeight);
            tft.drawCentreString(Lang::T(Lang::HOTSPOT_PROMPT), tft.width() / 2, tft.height() / 2);
            tft.drawCenterString(WiFiManagerName, tft.width() / 2, tft.height() / 2 + lineHeight);
            }
        );
    }
}