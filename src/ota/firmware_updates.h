#pragma once

void startFirmwareUpdates(bool startupHealthy);

void confirmFirmware();
void expireFirmwareTrial();

constexpr int OTA_IDLE = -1;
constexpr int OTA_VERIFYING = 101;
constexpr int OTA_RESTARTING = 102;

int firmwareUpdateProgress();
