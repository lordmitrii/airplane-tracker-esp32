#include "diagnostics/config_log.h"

#include <Arduino.h>

namespace
{
    void printConfig(const char* label, const RemoteConfig& config)
    {
        Serial.printf("%s: brightness %d, accent #%06X, text \"%s\"\r\n", label, config.brightness,
                      static_cast<unsigned>(config.accentColor), config.idleText.c_str());
    }
}  // namespace

void logConfigInUse(const RemoteConfig& config)
{
    printConfig("config in use", config);
}

void logConfigResult(const ConfigSyncResult& result, const RemoteConfig& config)
{
    switch (result.status)
    {
    case ConfigSyncStatus::NotDue:
    case ConfigSyncStatus::Unchanged:
        break;
    case ConfigSyncStatus::RequestFailed:
        Serial.printf("config request returned %d\r\n", result.httpStatus);
        break;
    case ConfigSyncStatus::Rejected:
        Serial.println("config file rejected, keeping the current one");
        break;
    case ConfigSyncStatus::Updated:
        printConfig("config updated", config);
        break;
    }
}
