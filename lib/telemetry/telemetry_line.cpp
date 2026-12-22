#include "telemetry_line.h"

std::string telemetryLine(const TelemetrySample& sample)
{
    return "plane_tracker,device=display,fw=" + std::to_string(sample.firmware) +
           " uptime=" + std::to_string(sample.uptimeSeconds) +
           ",heap_free=" + std::to_string(sample.heapFree) +
           ",heap_min=" + std::to_string(sample.heapMin) +
           ",heap_block=" + std::to_string(sample.heapBlock) +
           ",rssi=" + std::to_string(sample.rssi) +
           ",boots=" + std::to_string(sample.health.boots) +
           ",reset_reason=" + std::to_string(sample.health.resetReason) +
           ",restart_cause=" + std::to_string(sample.health.restartCause) +
           ",fetch_ok=" + std::to_string(sample.health.fetchOk) +
           ",fetch_fail=" + std::to_string(sample.health.fetchFail) +
           ",fetch_status=" + std::to_string(sample.health.fetchStatus) +
           ",wifi_reconnects=" + std::to_string(sample.health.wifiReconnects) +
           ",ota_fail=" + std::to_string(sample.health.otaFail) +
           ",firmware_bytes=" + std::to_string(sample.storage.firmwareBytes) +
           ",slot_bytes=" + std::to_string(sample.storage.slotBytes) +
           ",nvs_used=" + std::to_string(sample.storage.nvsUsed) +
           ",nvs_total=" + std::to_string(sample.storage.nvsTotal);
}
