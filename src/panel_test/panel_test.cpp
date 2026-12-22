#include <Arduino.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

#include "display/panel_pins.h"

namespace
{
    constexpr int PANEL_WIDTH = 64;
    constexpr int PANEL_HEIGHT = 32;
    constexpr int PANEL_CHAIN = 1;
    constexpr uint8_t BRIGHTNESS = 30;
    constexpr uint32_t SCREEN_MS = 3000;

    MatrixPanel_I2S_DMA* panel = nullptr;

    void showColor(const char* name, uint8_t red, uint8_t green, uint8_t blue)
    {
        Serial.println(name);
        panel->fillScreenRGB888(red, green, blue);
        panel->setTextColor(panel->color565(0, 0, 0));
        panel->setCursor(2, 2);
        panel->print(name);
        delay(SCREEN_MS);
    }

    void showText()
    {
        Serial.println("TEXT");
        panel->clearScreen();
        panel->drawRect(0, 0, PANEL_WIDTH, PANEL_HEIGHT, panel->color565(255, 255, 255));
        panel->setTextColor(panel->color565(253, 225, 0));
        panel->setCursor(3, 4);
        panel->print("HELLO");
        panel->setCursor(3, 18);
        panel->print("MOHIT");
        delay(SCREEN_MS);
    }
}  // namespace

void setup()
{
    Serial.begin(115200);

    HUB75_I2S_CFG config(PANEL_WIDTH, PANEL_HEIGHT, PANEL_CHAIN);
    config.driver = HUB75_I2S_CFG::FM6124;
    configurePanelPins(config);

    panel = new MatrixPanel_I2S_DMA(config);
    if (!panel->begin())
    {
        Serial.println("panel init failed");
    }
    panel->setBrightness8(BRIGHTNESS);
    panel->clearScreen();
}

void loop()
{
    showColor("RED", 255, 0, 0);
    showColor("GREEN", 0, 255, 0);
    showColor("BLUE", 0, 0, 255);
    showText();
}
