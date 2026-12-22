# Telemetry

The ESP32 sends its health to Grafana Cloud every 60 seconds, so we can see if it is online and why it restarted.

## Setup

Copy `include/telemetry_config.example.h` to `include/telemetry_config.h`, fill in your values and run `just flash`. The token needs only the `metrics:write` scope.

The device saves these values, therefore later OTA updates keep sending data although the release builds do not contain the token.

To add the dashboard, import `observability/grafana-dashboard.json` in Grafana.

## Metrics

All of them start with `plane_tracker_`.

| Metric | Meaning |
|---|---|
| `uptime`, `boots` | Seconds since boot and number of boots |
| `reset_reason` | 1 power on, 4 crash, 5 to 7 watchdog, 9 brownout, 11 USB |
| `restart_cause` | 1 setup, 2 reset button, 3 Wi-Fi, 4 update, 5 rollback |
| `heap_free`, `heap_min`, `heap_block` | Free memory, lowest free memory and largest free block |
| `rssi`, `wifi_reconnects` | Wi-Fi signal and reconnects |
| `fetch_ok`, `fetch_fail`, `fetch_status` | Flight requests and the last failed HTTP status |
| `ota_fail` | Failed updates |
| `firmware_bytes`, `slot_bytes` | Firmware size and the size of its update slot |
| `nvs_used`, `nvs_total` | Used and total entries in settings storage |
