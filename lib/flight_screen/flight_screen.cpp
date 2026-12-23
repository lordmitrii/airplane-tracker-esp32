#include "flight_screen.h"

#include <algorithm>
#include <utility>

#include "aircraft_name.h"
#include "interest.h"

namespace
{
    constexpr uint32_t SCROLL_PAUSE_MS = 1500;
    constexpr uint32_t SCROLL_STEP_MS = 70;

    constexpr int NORMAL_CHARACTER_WIDTH_PX = 6;
    constexpr int SMALL_CHARACTER_WIDTH_PX = 4;
    constexpr int NORMAL_LINE_HEIGHT_PX = 8;
    constexpr int SMALL_LINE_HEIGHT_PX = 5;

    constexpr int TREND_GAP_PX = 1;

    constexpr int TREND_THRESHOLD_FPM = 128;

    constexpr unsigned char FIRST_PRINTABLE = ' ';
    constexpr unsigned char LAST_PRINTABLE = '~';
    constexpr unsigned char LATIN_PREFIX = 0xC3;
    constexpr unsigned char FIRST_LATIN_LETTER = 0x80;

    constexpr const char* LATIN_BASE_LETTERS =
        "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";

    std::pair<std::string, std::string> splitForTwoLines(const std::string& text)
    {
        if (text.size() <= NORMAL_COLUMNS)
        {
            return {text, ""};
        }

        const size_t space = text.rfind(' ', NORMAL_COLUMNS);
        if (space == std::string::npos)
        {
            return {text.substr(0, NORMAL_COLUMNS), text.substr(NORMAL_COLUMNS)};
        }
        return {text.substr(0, space), text.substr(space + 1)};
    }

    ScreenLine normalLine(int row, const std::string& text, Tone tone)
    {
        return {SCREEN_PADDING_PX, SCREEN_PADDING_PX + row * NORMAL_LINE_HEIGHT_PX, TextSize::Normal,
                text, tone};
    }

    TextSize fontSize(int font)
    {
        return font == 0 ? TextSize::Small : TextSize::Normal;
    }

    int lineHeight(TextSize size)
    {
        return size == TextSize::Small ? SMALL_LINE_HEIGHT_PX : NORMAL_LINE_HEIGHT_PX;
    }

    ScreenLine altitudeLine(int altitudeFt, const std::array<ScreenLine, SCREEN_LINES>& lines,
                            const Layout& layout)
    {
        const TextSize size = fontSize(layout.altitudeFont);
        int spaceTaken = 0;
        for (const ScreenLine& line : {lines[0], lines[1], lines[2]})
        {
            const bool sharesRow = line.y < layout.altitudeY + lineHeight(size) &&
                                   layout.altitudeY < line.y + lineHeight(line.size);
            if (sharesRow)
            {
                const int lineEnd = line.x + textWidth(line.text, line.size);
                spaceTaken = std::max(spaceTaken, lineEnd + SCREEN_PADDING_PX + TREND_SIZE_PX +
                                                      TREND_GAP_PX);
            }
        }

        std::string altitude = std::to_string(altitudeFt) + "ft";
        if (spaceTaken + textWidth(altitude, size) > layout.altitudeRight)
        {
            altitude = std::to_string(altitudeFt);
        }

        const int x = layout.altitudeRight - textWidth(altitude, size);
        return {x, layout.altitudeY, size, altitude, Tone::Primary};
    }
}  // namespace

bool operator==(const ScreenLine& left, const ScreenLine& right)
{
    return left.x == right.x && left.y == right.y && left.size == right.size &&
           left.text == right.text && left.tone == right.tone;
}

Screen flightScreen(const Aircraft& aircraft, const std::optional<Route>& route,
                    const Layout& layout)
{
    Airline airline = airlineFor(aircraft.callsign);
    if (route && !route->airline.empty())
    {
        airline.name = toDisplayText(route->airline);
    }

    const std::string callsign = aircraft.callsign.empty() ? "UNKNOWN" : aircraft.callsign;
    const std::string journey = route ? route->originIata + ">" + route->destinationIata : callsign;

    Screen screen;
    screen.lines[0] = {layout.airlineX, layout.airlineY, fontSize(layout.airlineFont),
                       airline.name.empty() ? callsign : airline.name, Tone::Primary};
    screen.lines[1] = {layout.modelX, layout.modelY, fontSize(layout.modelFont),
                       aircraftName(aircraft.type), Tone::Secondary};
    screen.lines[2] = {layout.routeX, layout.routeY, fontSize(layout.routeFont), journey,
                       Tone::Accent};
    screen.lines[3] = altitudeLine(aircraft.altitudeFt, screen.lines, layout);
    screen.badgeBox = {layout.logoX, layout.logoY, layout.logoSize};
    screen.badge = airline;
    screen.trend = trendFor(aircraft.verticalRateFpm);
    screen.rare = interestOf(aircraft) == Interest::Rare;
    return screen;
}

Screen idleScreen(const std::string& idleText)
{
    Screen screen;
    screen.lines[1] = normalLine(1, idleText.empty() ? "NO PLANES" : idleText, Tone::Accent);
    return screen;
}

Screen messageScreen(const std::string& title, const std::string& detail)
{
    Screen screen;
    screen.lines[1] = normalLine(1, title, Tone::Accent);
    screen.lines[2] = normalLine(2, detail, Tone::Primary);
    return screen;
}

Screen setupScreen(const std::string& accessPointName)
{
    const auto name = splitForTwoLines(accessPointName);

    Screen screen;
    screen.lines[0] = normalLine(0, "JOIN WIFI", Tone::Accent);
    screen.lines[1] = normalLine(1, name.first, Tone::Primary);
    screen.lines[2] = normalLine(2, name.second, Tone::Primary);
    screen.lines[3] = normalLine(3, "to set up", Tone::Secondary);
    return screen;
}

std::string toDisplayText(const std::string& utf8)
{
    std::string text;
    for (size_t i = 0; i < utf8.size(); ++i)
    {
        const unsigned char byte = static_cast<unsigned char>(utf8[i]);
        if (byte >= FIRST_PRINTABLE && byte <= LAST_PRINTABLE)
        {
            text.push_back(utf8[i]);
        }
        else if (byte == LATIN_PREFIX && i + 1 < utf8.size())
        {
            const unsigned char next = static_cast<unsigned char>(utf8[++i]);
            if (next >= FIRST_LATIN_LETTER && next < FIRST_LATIN_LETTER + 64)
            {
                text.push_back(LATIN_BASE_LETTERS[next - FIRST_LATIN_LETTER]);
            }
        }
    }
    return text;
}

Trend trendFor(int verticalRateFpm)
{
    if (verticalRateFpm > TREND_THRESHOLD_FPM)
    {
        return Trend::Climbing;
    }
    if (verticalRateFpm < -TREND_THRESHOLD_FPM)
    {
        return Trend::Descending;
    }
    return Trend::Level;
}

int textWidth(const std::string& text, TextSize size)
{
    if (text.empty())
    {
        return 0;
    }
    const int characterWidth =
        size == TextSize::Small ? SMALL_CHARACTER_WIDTH_PX : NORMAL_CHARACTER_WIDTH_PX;
    return static_cast<int>(text.size()) * characterWidth - 1;
}

int scrollOffset(const ScreenLine& line, uint32_t elapsedMs)
{
    const int visibleWidth = SCREEN_WIDTH_PX - SCREEN_PADDING_PX - line.x;
    const int overflow = textWidth(line.text, line.size) - visibleWidth;
    if (overflow <= 0)
    {
        return 0;
    }

    const uint32_t travelMs = static_cast<uint32_t>(overflow) * SCROLL_STEP_MS;
    const uint32_t timeInCycle = elapsedMs % (SCROLL_PAUSE_MS + travelMs + SCROLL_PAUSE_MS);
    if (timeInCycle < SCROLL_PAUSE_MS)
    {
        return 0;
    }
    if (timeInCycle >= SCROLL_PAUSE_MS + travelMs)
    {
        return overflow;
    }
    return static_cast<int>((timeInCycle - SCROLL_PAUSE_MS) / SCROLL_STEP_MS);
}
