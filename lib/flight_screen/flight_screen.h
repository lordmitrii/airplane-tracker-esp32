#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "aircraft.h"
#include "airline_badge.h"
#include "layout.h"
#include "route.h"

constexpr size_t SCREEN_LINES = 4;
constexpr size_t NORMAL_COLUMNS = 10;
constexpr int SCREEN_WIDTH_PX = 64;
constexpr int SCREEN_PADDING_PX = 1;
constexpr int BADGE_SIZE_PX = 16;
constexpr int TREND_SIZE_PX = 5;

enum class Tone
{
    Accent,
    Primary,
    Secondary,
};

enum class TextSize
{
    Normal,
    Small,
};

enum class Trend
{
    Level,
    Climbing,
    Descending,
};

struct ScreenLine
{
    int x = 0;
    int y = 0;
    TextSize size = TextSize::Normal;
    std::string text;
    Tone tone = Tone::Primary;
};

struct BadgeBox
{
    int x = SCREEN_PADDING_PX;
    int y = SCREEN_PADDING_PX;
    int size = BADGE_SIZE_PX;
};

struct Screen
{
    std::array<ScreenLine, SCREEN_LINES> lines;
    std::optional<Airline> badge;
    std::optional<Trend> trend;
    BadgeBox badgeBox;
    bool rare = false;
};

bool operator==(const ScreenLine& left, const ScreenLine& right);

Screen flightScreen(const Aircraft& aircraft, const std::optional<Route>& route,
                    const Layout& layout = {});
Screen idleScreen(const std::string& idleText);
Screen messageScreen(const std::string& title, const std::string& detail);
Screen setupScreen(const std::string& accessPointName);

std::string toDisplayText(const std::string& utf8);
Trend trendFor(int verticalRateFpm);

int textWidth(const std::string& text, TextSize size);
int scrollOffset(const ScreenLine& line, uint32_t elapsedMs);
