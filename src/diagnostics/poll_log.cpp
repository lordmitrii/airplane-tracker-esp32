#include "diagnostics/poll_log.h"

#include <Arduino.h>

namespace
{
    void logFound(const PollResult& result)
    {
        Serial.printf("[%s] %u aircraft, nearest: %s %s %d ft", providerName(result.provider),
                      static_cast<unsigned>(result.aircraftCount), result.nearest->callsign.c_str(),
                      result.nearest->type.c_str(), result.nearest->altitudeFt);

        if (result.route)
        {
            Serial.printf("  %s > %s", result.route->originIata.c_str(),
                          result.route->destinationIata.c_str());
            if (!result.route->airline.empty())
            {
                Serial.printf(" (%s)", result.route->airline.c_str());
            }
        }
        Serial.println();
    }
}  // namespace

void logPollResult(const PollResult& result)
{
    switch (result.status)
    {
    case PollStatus::NotDue:
        break;
    case PollStatus::RequestFailed:
        Serial.printf("[%s] no aircraft data, status %d\r\n", providerName(result.provider),
                      result.httpStatus);
        break;
    case PollStatus::NothingAirborne:
        Serial.printf("[%s] %u aircraft, none airborne\r\n", providerName(result.provider),
                      static_cast<unsigned>(result.aircraftCount));
        break;
    case PollStatus::Found:
        logFound(result);
        break;
    }
}
