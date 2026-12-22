#include "aircraft_name.h"

namespace
{
    struct KnownType
    {
        const char* code;
        const char* name;
    };

    constexpr KnownType KNOWN_TYPES[] = {
        {"A319", "A319"},        {"A320", "A320"},        {"A321", "A321"},
        {"A19N", "A319neo"},     {"A20N", "A320neo"},     {"A21N", "A321neo"},
        {"A332", "A330-200"},    {"A333", "A330-300"},    {"A339", "A330-900"},
        {"A343", "A340-300"},    {"A359", "A350-900"},    {"A35K", "A350-1000"},
        {"A388", "A380-800"},    {"BCS1", "A220-100"},    {"BCS3", "A220-300"},
        {"B737", "737-700"},     {"B738", "737-800"},     {"B739", "737-900"},
        {"B38M", "737 MAX 8"},   {"B39M", "737 MAX 9"},   {"B752", "757-200"},
        {"B763", "767-300"},     {"B772", "777-200"},     {"B77L", "777-200LR"},
        {"B77W", "777-300ER"},   {"B788", "787-8"},       {"B789", "787-9"},
        {"B78X", "787-10"},      {"B744", "747-400"},     {"B748", "747-8"},
        {"E170", "E170"},        {"E190", "E190"},        {"E195", "E195"},
        {"E290", "E190-E2"},     {"E295", "E195-E2"},     {"AT76", "ATR 72"},
        {"DH8D", "Dash 8-400"},  {"GLF6", "G650"},        {"GL7T", "Global 7500"},
        {"C56X", "Citation XLS"}, {"E55P", "Phenom 300"}, {"PC12", "PC-12"},
        {"C172", "Cessna 172"},  {"P28A", "PA-28"},       {"DA42", "DA42"},
    };
}  // namespace

std::string aircraftName(const std::string& typeCode)
{
    for (const KnownType& type : KNOWN_TYPES)
    {
        if (typeCode == type.code)
        {
            return type.name;
        }
    }
    return typeCode;
}
