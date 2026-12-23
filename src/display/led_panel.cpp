#include "display/led_panel.h"

#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <Fonts/TomThumb.h>

#include "display/airline_logos.h"
#include "display/panel_pins.h"

namespace
{
    constexpr int PANEL_HEIGHT = 32;
    constexpr int PANELS_CHAINED = 1;
    constexpr int SMALL_FONT_BASELINE_PX = 5;
    constexpr int NORMAL_FONT_HEIGHT_PX = 7;
    constexpr int SMALL_FONT_HEIGHT_PX = 5;
    constexpr int MAX_BRIGHTNESS_8BIT = 160;

    constexpr uint32_t PRIMARY_COLOR = 0xFFFFFF;
    constexpr uint32_t SECONDARY_COLOR = 0x00B4FF;
    constexpr uint32_t CLIMB_COLOR = 0x00FF00;
    constexpr uint32_t DESCENT_COLOR = 0xFF8000;
    constexpr uint32_t LEVEL_COLOR = 0x808080;
    constexpr uint32_t RARE_COLOR = 0xFFC000;
    constexpr uint32_t RARE_STEP_MS = 15;
    constexpr int RARE_TRAIL_PX = 48;

    constexpr uint8_t CLIMB_ICON[] = {0x20, 0x70, 0xA8, 0x20, 0x20};
    constexpr uint8_t DESCENT_ICON[] = {0x20, 0x20, 0xA8, 0x70, 0x20};
    constexpr uint8_t LEVEL_ICON[] = {0x00, 0x00, 0xF8, 0x00, 0x00};

    HUB75_I2S_CFG panelConfig()
    {
        HUB75_I2S_CFG config(SCREEN_WIDTH_PX, PANEL_HEIGHT, PANELS_CHAINED);
        configurePanelPins(config);
        config.driver = HUB75_I2S_CFG::FM6124;
        config.double_buff = true;
        config.i2sspeed = HUB75_I2S_CFG::HZ_8M;
        return config;
    }
}  // namespace

LedPanel::LedPanel() = default;
LedPanel::~LedPanel() = default;

bool LedPanel::begin()
{
    matrix_ = std::make_unique<MatrixPanel_I2S_DMA>(panelConfig());
    if (!matrix_->begin())
    {
        matrix_.reset();
        return false;
    }
    matrix_->setTextWrap(false);
    matrix_->clearScreen();
    return true;
}

void LedPanel::setBrightness(int percent)
{
    if (matrix_)
    {
        matrix_->setBrightness8(percent * MAX_BRIGHTNESS_8BIT / 100);
    }
}

void LedPanel::render(const Screen& screen, uint32_t accentColor, uint32_t elapsedMs)
{
    if (!matrix_)
    {
        return;
    }

    matrix_->clearScreen();
    for (const ScreenLine& line : screen.lines)
    {
        drawText(line.text, line.size, line.x - scrollOffset(line, elapsedMs), line.y,
                 colorFor(line.tone, accentColor));
    }
    if (screen.badge)
    {
        drawBadge(*screen.badge, screen.badgeBox);
    }
    if (screen.trend)
    {
        drawTrend(*screen.trend, screen.lines.back());
    }
    if (screen.rare)
    {
        drawRareOutline(elapsedMs);
    }
    matrix_->flipDMABuffer();
}

void LedPanel::renderUpdate(const char* phase, const std::string& value, int percent, uint32_t accentColor)
{
    if (!matrix_)
    {
        return;
    }

    constexpr int BAR_X = 4;
    constexpr int BAR_Y = 25;
    constexpr int BAR_WIDTH = SCREEN_WIDTH_PX - 2 * BAR_X;
    constexpr int BAR_HEIGHT = 3;
    const int filled = (BAR_WIDTH - 2) * percent / 100;
    const uint16_t accent = color(accentColor);

    matrix_->clearScreen();
    const int phaseX = (SCREEN_WIDTH_PX - textWidth(phase, TextSize::Small)) / 2;
    drawText(phase, TextSize::Small, phaseX, 3, accent);
    const int valueX = (SCREEN_WIDTH_PX - textWidth(value, TextSize::Normal)) / 2;
    drawText(value, TextSize::Normal, valueX, 13, color(PRIMARY_COLOR));

    matrix_->fillRoundRect(BAR_X, BAR_Y, BAR_WIDTH, BAR_HEIGHT, 1,
                          color((accentColor & 0xE0E0E0) >> 3));
    if (filled > 0)
    {
        matrix_->drawFastHLine(BAR_X + 1, BAR_Y + 1, filled, accent);
    }
    matrix_->flipDMABuffer();
}

void LedPanel::drawText(const std::string& text, TextSize size, int x, int y, uint16_t textColor)
{
    const bool isSmall = size == TextSize::Small;
    matrix_->setFont(isSmall ? &TomThumb : nullptr);
    matrix_->setTextColor(textColor);
    matrix_->setCursor(x, isSmall ? y + SMALL_FONT_BASELINE_PX : y);
    matrix_->print(text.c_str());
}

void LedPanel::drawBadge(const Airline& airline, const BadgeBox& box)
{
    matrix_->fillRect(box.x - SCREEN_PADDING_PX, box.y - SCREEN_PADDING_PX,
                      box.size + 2 * SCREEN_PADDING_PX, box.size + 2 * SCREEN_PADDING_PX, 0);

    const uint16_t* logo = airlineLogo(airline.code);
    if (logo != nullptr)
    {
        for (int y = 0; y < box.size; ++y)
        {
            for (int x = 0; x < box.size; ++x)
            {
                const int source = y * BADGE_SIZE_PX / box.size * BADGE_SIZE_PX +
                                   x * BADGE_SIZE_PX / box.size;
                matrix_->drawPixel(box.x + x, box.y + y, logo[source]);
            }
        }
        return;
    }

    matrix_->fillRect(box.x, box.y, box.size, box.size, color(airline.background));

    const bool fitsLarge = textWidth(airline.code, TextSize::Normal) < box.size;
    const TextSize size = fitsLarge ? TextSize::Normal : TextSize::Small;
    const int height = fitsLarge ? NORMAL_FONT_HEIGHT_PX : SMALL_FONT_HEIGHT_PX;

    drawText(airline.code, size, box.x + (box.size - textWidth(airline.code, size)) / 2,
             box.y + (box.size - height) / 2, color(airline.foreground));
}

void LedPanel::drawRareOutline(uint32_t elapsedMs)
{
    constexpr int RIGHT = SCREEN_WIDTH_PX - 1;
    constexpr int BOTTOM = PANEL_HEIGHT - 1;
    constexpr int LAP = 2 * (RIGHT + BOTTOM);
    const int head = elapsedMs / RARE_STEP_MS % LAP;

    for (int i = 0; i < RARE_TRAIL_PX; ++i)
    {
        const int at = (head - i + LAP) % LAP;
        int x = 0;
        int y = 0;
        if (at < RIGHT)
        {
            x = at;
        }
        else if (at < RIGHT + BOTTOM)
        {
            x = RIGHT;
            y = at - RIGHT;
        }
        else if (at < 2 * RIGHT + BOTTOM)
        {
            x = RIGHT - (at - RIGHT - BOTTOM);
            y = BOTTOM;
        }
        else
        {
            y = BOTTOM - (at - 2 * RIGHT - BOTTOM);
        }
        matrix_->drawPixel(x, y, color(RARE_COLOR));
    }
}

void LedPanel::drawTrend(Trend trend, const ScreenLine& altitude)
{
    const uint8_t* icon = LEVEL_ICON;
    uint32_t rgb = LEVEL_COLOR;
    if (trend == Trend::Climbing)
    {
        icon = CLIMB_ICON;
        rgb = CLIMB_COLOR;
    }
    else if (trend == Trend::Descending)
    {
        icon = DESCENT_ICON;
        rgb = DESCENT_COLOR;
    }

    matrix_->drawBitmap(altitude.x - TREND_SIZE_PX - 1, altitude.y, icon, TREND_SIZE_PX,
                        TREND_SIZE_PX, color(rgb));
}

uint16_t LedPanel::color(uint32_t rgb) const
{
    return matrix_->color565((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

uint16_t LedPanel::colorFor(Tone tone, uint32_t accentColor) const
{
    const uint32_t rgb = tone == Tone::Accent    ? accentColor
                         : tone == Tone::Primary ? PRIMARY_COLOR
                                                 : SECONDARY_COLOR;
    return color(rgb);
}
