#include "config_sync.h"

#include <utility>

ConfigSync::ConfigSync(std::string url, const ConfigSyncTiming& timing, HttpGetter& http,
                       const Clock& clock, ConfigStorage& storage)
    : url_(std::move(url)),
      timing_(timing),
      http_(http),
      clock_(clock),
      storage_(storage),
      config_(loadSavedConfig())
{
}

ConfigSyncResult ConfigSync::update()
{
    const uint32_t nowMs = clock_.nowMs();
    if (url_.empty() || !isDue(nowMs))
    {
        return {};
    }

    lastFetchMs_ = nowMs;
    hasFetched_ = true;
    waitMs_ = timing_.intervalMs;

    const HttpResponse response = http_.get(url_);
    if (response.status != HTTP_STATUS_OK)
    {
        waitMs_ = timing_.retryMs;
        return {ConfigSyncStatus::RequestFailed, response.status};
    }

    const std::optional<RemoteConfig> fetched = parseRemoteConfig(response.body);
    if (!fetched)
    {
        return {ConfigSyncStatus::Rejected, response.status};
    }
    if (*fetched == config_)
    {
        return {ConfigSyncStatus::Unchanged, response.status};
    }

    config_ = *fetched;
    storage_.save(response.body);
    return {ConfigSyncStatus::Updated, response.status};
}

const RemoteConfig& ConfigSync::config() const
{
    return config_;
}

bool ConfigSync::isDue(uint32_t nowMs) const
{
    return !hasFetched_ || nowMs - lastFetchMs_ >= waitMs_;
}

RemoteConfig ConfigSync::loadSavedConfig() const
{
    const std::optional<std::string> saved = storage_.load();
    if (saved)
    {
        const std::optional<RemoteConfig> parsed = parseRemoteConfig(*saved);
        if (parsed)
        {
            return *parsed;
        }
    }
    return defaultRemoteConfig();
}
