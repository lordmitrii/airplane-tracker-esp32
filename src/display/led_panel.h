#pragma once

#include <cstdint>
#include <memory>

#include "flight_screen.h"

class MatrixPanel_I2S_DMA;

class LedPanel
{
public:
    LedPanel();
    ~LedPanel();

    bool begin();
    void setBrightness(int percent);
    void render(const Screen& screen, uint32_t accentColor, uint32_t elapsedMs);
    void renderUpdate(const char* phase, const std::string& value, int percent, uint32_t accentColor);

private:
    void drawText(const std::string& text, TextSize size, int x, int y, uint16_t color);
    void drawBadge(const Airline& airline, const BadgeBox& box);
    void drawRareOutline(uint32_t elapsedMs);
    void drawTrend(Trend trend, const ScreenLine& altitude);
    uint16_t color(uint32_t rgb) const;
    uint16_t colorFor(Tone tone, uint32_t accentColor) const;

    std::unique_ptr<MatrixPanel_I2S_DMA> matrix_;
};
