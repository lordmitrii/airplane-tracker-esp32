#include "diagnostics/status_monitor.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_system.h>

namespace
{
    const char* resetReasonName(esp_reset_reason_t reason)
    {
        switch (reason)
        {
        case ESP_RST_POWERON:
            return "power on";
        case ESP_RST_SW:
            return "software reset";
        case ESP_RST_PANIC:
            return "panic";
        case ESP_RST_INT_WDT:
            return "interrupt watchdog";
        case ESP_RST_TASK_WDT:
            return "task watchdog";
        case ESP_RST_WDT:
            return "other watchdog";
        case ESP_RST_BROWNOUT:
            return "brownout";
        default:
            return "other";
        }
    }
}  // namespace

void logResetReason()
{
    Serial.printf("reset reason: %s\r\n", resetReasonName(esp_reset_reason()));
}

StatusMonitor::StatusMonitor(uint32_t intervalMs) : intervalMs_(intervalMs) {}

void StatusMonitor::update()
{
    if (millis() - lastLogMs_ < intervalMs_)
    {
        return;
    }
    lastLogMs_ = millis();

    Serial.printf("status: up %lus, heap %u free (min %u), max block %u, ", millis() / 1000,
                  static_cast<unsigned>(ESP.getFreeHeap()), static_cast<unsigned>(ESP.getMinFreeHeap()),
                  static_cast<unsigned>(ESP.getMaxAllocHeap()));

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.printf("wifi %d dBm\r\n", WiFi.RSSI());
    }
    else
    {
        Serial.print("wifi down\r\n");
    }
}
