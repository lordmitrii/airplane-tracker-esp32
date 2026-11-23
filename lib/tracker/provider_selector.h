#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "provider.h"

class ProviderSelector
{
public:
    ProviderSelector(std::vector<Provider> providers, int failureThreshold,
                     uint32_t retryPreferredAfterMs);

    Provider current(uint32_t nowMs);
    void recordSuccess();
    void recordFailure(uint32_t nowMs);

private:
    void switchTo(size_t index, uint32_t nowMs);

    std::vector<Provider> providers_;
    int failureThreshold_;
    uint32_t retryPreferredAfterMs_;
    size_t index_ = 0;
    size_t fallbackIndex_ = 0;
    int consecutiveFailures_ = 0;
    uint32_t switchedAtMs_ = 0;
    bool onTrial_ = false;
};
