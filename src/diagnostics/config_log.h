#pragma once

#include "config_sync.h"

void logConfigInUse(const RemoteConfig& config);
void logConfigResult(const ConfigSyncResult& result, const RemoteConfig& config);
