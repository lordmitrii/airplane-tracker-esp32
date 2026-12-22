#pragma once

#include "telemetry_line.h"

enum class RestartCause
{
    None,
    SetupIncomplete,
    ResetButton,
    WifiFailed,
    OtaInstall,
    OtaRollback,
};

void recordBoot();
void saveRestartCause(RestartCause cause);
void countFetch(bool succeeded, int httpStatus);
void countWifiReconnect();
void countOtaFailure();
HealthCounts healthCounts();
