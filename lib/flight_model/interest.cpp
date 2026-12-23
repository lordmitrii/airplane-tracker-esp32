#include "interest.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <string>

namespace
{
    constexpr const char* RARE_TYPES[] = {"A124", "A225", "A337", "A388", "A3ST", "B741", "B742",
                                          "B744", "B748", "B52",  "BLCF", "CONC", "DC3",  "HURI",
                                          "LANC", "SPIT"};

    constexpr const char* NON_PASSENGER_OPERATORS[] = {
        "ABW", "ABX", "ATN", "BCS", "BOX", "CKS", "CLX", "DHK", "DHL", "EJA", "FDX", "GEC",
        "GTI", "HLE", "MPH", "NJE", "NPT", "SRD", "SWN", "TAY", "UKP", "UPS", "VJT"};

    template <size_t N>
    bool contains(const char* const (&list)[N], const std::string& value)
    {
        return std::find(std::begin(list), std::end(list), value) != std::end(list);
    }

    bool isAirlineCallsign(const std::string& callsign)
    {
        return callsign.size() > 3 &&
               std::all_of(callsign.begin(), callsign.begin() + 3,
                           [](unsigned char c) { return std::isupper(c); }) &&
               std::isdigit(static_cast<unsigned char>(callsign[3]));
    }

    bool isSmallCraft(const std::string& category)
    {
        return category == "A1" || category == "A7" || (!category.empty() && category[0] != 'A');
    }
}  // namespace

Interest interestOf(const Aircraft& aircraft)
{
    if (aircraft.military || contains(RARE_TYPES, aircraft.type))
    {
        return Interest::Rare;
    }
    if (isAirlineCallsign(aircraft.callsign) && !isSmallCraft(aircraft.category) &&
        !contains(NON_PASSENGER_OPERATORS, aircraft.callsign.substr(0, 3)))
    {
        return Interest::Passenger;
    }
    return Interest::Other;
}
