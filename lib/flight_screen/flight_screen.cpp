#include "flight_screen.h"

#include <utility>

#include "aircraft_name.h"

namespace
{
    constexpr uint32_t SCROLL_PAUSE_MS = 1500;
    constexpr uint32_t SCROLL_STEP_MS = 70;

    constexpr int NORMAL_CHARACTER_WIDTH_PX = 6;
    constexpr int SMALL_CHARACTER_WIDTH_PX = 4;
    constexpr int NORMAL_LINE_HEIGHT_PX = 8;

    constexpr int SCREEN_HEIGHT_PX = 32;
    constexpr int SMALL_LINE_HEIGHT_PX = 5;
    constexpr int BESIDE_BADGE_X = SCREEN_PADDING_PX + BADGE_SIZE_PX + SCREEN_PADDING_PX;
    constexpr int AIRLINE_Y = SCREEN_PADDING_PX;
    constexpr int MODEL_Y = AIRLINE_Y + SMALL_LINE_HEIGHT_PX + SCREEN_PADDING_PX;
    constexpr int BOTTOM_BAR_Y = SCREEN_HEIGHT_PX - SMALL_LINE_HEIGHT_PX - SCREEN_PADDING_PX;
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

    ScreenLine altitudeLine(int altitudeFt, const std::string& leftNeighbour)
    {
        const int spaceTaken = textWidth(leftNeighbour, TextSize::Small) + TREND_SIZE_PX +
                               TREND_GAP_PX + 2 * SCREEN_PADDING_PX;

        std::string altitude = std::to_string(altitudeFt) + "ft";
        if (spaceTaken + textWidth(altitude, TextSize::Small) >= SCREEN_WIDTH_PX)
        {
            altitude = std::to_string(altitudeFt);
        }

        const int x = SCREEN_WIDTH_PX - SCREEN_PADDING_PX - textWidth(altitude, TextSize::Small);
        return {x, BOTTOM_BAR_Y, TextSize::Small, altitude, Tone::Primary};
    }
}  // namespace

bool operator==(const ScreenLine& left, const ScreenLine& right)
{
    return left.x == right.x && left.y == right.y && left.size == right.size &&
           left.text == right.text && left.tone == right.tone;
}

Screen flightScreen(const Aircraft& aircraft, const std::optional<Route>& route)
{
    Airline airline = airlineFor(aircraft.callsign);
    if (route && !route->airline.empty())
    {
        airline.name = toDisplayText(route->airline);
    }

    const std::string callsign = aircraft.callsign.empty() ? "UNKNOWN" : aircraft.callsign;
    const std::string journey = route ? route->originIata + ">" + route->destinationIata : callsign;

    Screen screen;
    screen.lines[0] = {BESIDE_BADGE_X, AIRLINE_Y, TextSize::Small,
                       airline.name.empty() ? callsign : airline.name, Tone::Primary};
    screen.lines[1] = {BESIDE_BADGE_X, MODEL_Y, TextSize::Small, aircraftName(aircraft.type),
                       Tone::Secondary};
    screen.lines[2] = {SCREEN_PADDING_PX, BOTTOM_BAR_Y, TextSize::Small, journey, Tone::Accent};
    screen.lines[3] = altitudeLine(aircraft.altitudeFt, journey);
    screen.badge = airline;
    screen.trend = trendFor(aircraft.verticalRateFpm);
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
