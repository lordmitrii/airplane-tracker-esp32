#include "provider_selector.h"

#include <utility>

ProviderSelector::ProviderSelector(std::vector<Provider> providers, int failureThreshold,
                                   uint32_t retryPreferredAfterMs)
    : providers_(std::move(providers)),
      failureThreshold_(failureThreshold),
      retryPreferredAfterMs_(retryPreferredAfterMs)
{
    if (providers_.empty())
    {
        providers_.push_back(Provider::AdsbFi);
    }
}

Provider ProviderSelector::current(uint32_t nowMs)
{
    const bool isOnFallback = index_ != 0;
    if (isOnFallback && nowMs - switchedAtMs_ >= retryPreferredAfterMs_)
    {
        fallbackIndex_ = index_;
        onTrial_ = true;
        switchTo(0, nowMs);
    }
    return providers_[index_];
}

void ProviderSelector::recordSuccess()
{
    consecutiveFailures_ = 0;
    onTrial_ = false;
}

void ProviderSelector::recordFailure(uint32_t nowMs)
{
    if (onTrial_)
    {
        onTrial_ = false;
        switchTo(fallbackIndex_, nowMs);
        return;
    }

    ++consecutiveFailures_;
    if (consecutiveFailures_ >= failureThreshold_)
    {
        switchTo((index_ + 1) % providers_.size(), nowMs);
    }
}

void ProviderSelector::switchTo(size_t index, uint32_t nowMs)
{
    index_ = index;
    consecutiveFailures_ = 0;
    switchedAtMs_ = nowMs;
}
