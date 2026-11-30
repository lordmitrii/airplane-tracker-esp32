#pragma once

#include <cstdint>
#include <string>

#include "clock.h"
#include "config_storage.h"
#include "http_getter.h"
#include "remote_config.h"

enum class ConfigSyncStatus
{
    NotDue,
    RequestFailed,
    Rejected,
    Unchanged,
    Updated,
};

struct ConfigSyncResult
{
    ConfigSyncStatus status = ConfigSyncStatus::NotDue;
    int httpStatus = 0;
};

struct ConfigSyncTiming
{
    uint32_t intervalMs;
    uint32_t retryMs;
};

class ConfigSync
{
public:
    ConfigSync(std::string url, const ConfigSyncTiming& timing, HttpGetter& http,
               const Clock& clock, ConfigStorage& storage);

    ConfigSyncResult update();
    const RemoteConfig& config() const;

private:
    bool isDue(uint32_t nowMs) const;
    RemoteConfig loadSavedConfig() const;

    std::string url_;
    ConfigSyncTiming timing_;
    HttpGetter& http_;
    const Clock& clock_;
    ConfigStorage& storage_;
    RemoteConfig config_;
    uint32_t lastFetchMs_ = 0;
    uint32_t waitMs_ = 0;
    bool hasFetched_ = false;
};
