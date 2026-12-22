#include <unity.h>

#include "telemetry_line.h"

void setUp() {}
void tearDown() {}

void test_line_has_tags_and_fields() {
    const std::string line = telemetryLine({3000, 60, 142000, 120000, 81000, -61,
                                             {7, 3, 2, 40, 1, 500, 4, 0},
                                             {2800000, 6553600, 30, 630}});

    TEST_ASSERT_EQUAL_STRING(
        "plane_tracker,device=display,fw=3000 "
        "uptime=60,heap_free=142000,heap_min=120000,heap_block=81000,rssi=-61,"
        "boots=7,reset_reason=3,restart_cause=2,fetch_ok=40,fetch_fail=1,fetch_status=500,"
        "wifi_reconnects=4,ota_fail=0,"
        "firmware_bytes=2800000,slot_bytes=6553600,nvs_used=30,nvs_total=630",
        line.c_str());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_line_has_tags_and_fields);
    return UNITY_END();
}
