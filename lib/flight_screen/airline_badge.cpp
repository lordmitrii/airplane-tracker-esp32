#include "airline_badge.h"

#include <cctype>
#include <cstring>

namespace
{
    constexpr size_t ICAO_PREFIX_LENGTH = 3;
    constexpr uint32_t UNKNOWN_BACKGROUND = 0x404040;
    constexpr uint32_t WHITE = 0xFFFFFF;

    struct KnownAirline
    {
        const char* prefix;
        const char* name;
        const char* code;
        uint32_t background;
        uint32_t foreground;
    };

    constexpr KnownAirline KNOWN_AIRLINES[] = {
        {"EZY", "easyJet", "U2", 0xFF6600, WHITE},
        {"EJU", "easyJet", "U2", 0xFF6600, WHITE},
        {"EZS", "easyJet", "U2", 0xFF6600, WHITE},
        {"RYR", "Ryanair", "FR", 0x073590, 0xF1C933},
        {"RUK", "Ryanair", "FR", 0x073590, 0xF1C933},
        {"BAW", "British Airways", "BA", 0x1D2A7A, WHITE},
        {"SHT", "British Airways", "BA", 0x1D2A7A, WHITE},
        {"WZZ", "Wizz Air", "W6", 0xC6007E, WHITE},
        {"WUK", "Wizz Air", "W9", 0xC6007E, WHITE},
        {"TOM", "TUI", "BY", 0x70CBF4, 0xD40E14},
        {"EXS", "Jet2", "LS", 0xE2231A, WHITE},
        {"VIR", "Virgin Atlantic", "VS", 0xDA0530, WHITE},
        {"EIN", "Aer Lingus", "EI", 0x006C5B, WHITE},
        {"LOG", "Loganair", "LM", 0xB5121B, WHITE},
        {"KLM", "KLM", "KL", 0x00A1DE, WHITE},
        {"DLH", "Lufthansa", "LH", 0x05164D, 0xFFAD00},
        {"AFR", "Air France", "AF", 0x002157, WHITE},
        {"IBE", "Iberia", "IB", 0xD7192D, 0xF9B000},
        {"UAE", "Emirates", "EK", 0xD71921, WHITE},
        {"QTR", "Qatar Airways", "QR", 0x5C0632, WHITE},
        {"THY", "Turkish Airlines", "TK", 0xC70A0C, WHITE},
        {"AAL", "American", "AA", 0x0078D2, WHITE},
        {"UAL", "United", "UA", 0x005DAA, WHITE},
        {"DAL", "Delta", "DL", 0x003366, 0xC8102E},
    };

    bool hasAirlinePrefix(const std::string& callsign)
    {
        if (callsign.size() <= ICAO_PREFIX_LENGTH)
        {
            return false;
        }
        for (size_t i = 0; i < ICAO_PREFIX_LENGTH; ++i)
        {
            if (std::isalpha(static_cast<unsigned char>(callsign[i])) == 0)
            {
                return false;
            }
        }
        return std::isdigit(static_cast<unsigned char>(callsign[ICAO_PREFIX_LENGTH])) != 0;
    }
}  // namespace

Airline airlineFor(const std::string& callsign)
{
    if (!hasAirlinePrefix(callsign))
    {
        return {"Private", "PVT", UNKNOWN_BACKGROUND, WHITE};
    }

    const std::string prefix = callsign.substr(0, ICAO_PREFIX_LENGTH);
    for (const KnownAirline& airline : KNOWN_AIRLINES)
    {
        if (prefix == airline.prefix)
        {
            return {airline.name, airline.code, airline.background, airline.foreground};
        }
    }
    return {"", prefix, UNKNOWN_BACKGROUND, WHITE};
}
