#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

struct OtaManifest
{
    uint32_t revision;
    uint32_t size;
    std::string url;
    std::array<uint8_t, 32> sha256;
};

std::optional<OtaManifest> parseOtaManifest(std::string_view json, std::string_view manifestUrl,
                                            uint32_t currentRevision, uint32_t slotSize);
