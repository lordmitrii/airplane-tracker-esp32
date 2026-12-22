#include "ota_manifest.h"

#include <ArduinoJson.h>

namespace
{
    std::string_view httpsOrigin(std::string_view url)
    {
        constexpr std::string_view prefix = "https://";
        if (url.substr(0, prefix.size()) != prefix ||
            url.find_first_of(" \\?#\r\n\t") != std::string_view::npos)
        {
            return {};
        }
        const size_t slash = url.find('/', prefix.size());
        if (slash == std::string_view::npos || slash == prefix.size())
        {
            return {};
        }
        const auto host = url.substr(prefix.size(), slash - prefix.size());
        if (host.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-:") !=
            std::string_view::npos)
        {
            return {};
        }
        return url.substr(0, slash);
    }

    int hexDigit(char value)
    {
        if (value >= '0' && value <= '9')
        {
            return value - '0';
        }
        if (value >= 'a' && value <= 'f')
        {
            return value - 'a' + 10;
        }
        return -1;
    }
}  // namespace

std::optional<OtaManifest> parseOtaManifest(std::string_view json, std::string_view manifestUrl,
                                            uint32_t currentRevision, uint32_t slotSize)
{
    JsonDocument document;
    if (deserializeJson(document, json.data(), json.size()))
    {
        return std::nullopt;
    }
    const std::string_view target = document["target"] | "";
    const uint32_t revision = document["revision"] | uint32_t{0};
    const uint32_t size = document["size"] | uint32_t{0};
    const std::string_view url = document["url"] | "";
    const std::string_view hash = document["sha256"] | "";
    const auto origin = httpsOrigin(manifestUrl);
    if (target != "seengreat-esp32s3-audio" || revision <= currentRevision ||
        size == 0 || size > slotSize || origin.empty() || httpsOrigin(url) != origin ||
        hash.size() != 64)
    {
        return std::nullopt;
    }

    OtaManifest result{revision, size, std::string(url), {}};
    for (size_t i = 0; i < result.sha256.size(); ++i)
    {
        const int high = hexDigit(hash[i * 2]);
        const int low = hexDigit(hash[i * 2 + 1]);
        if (high < 0 || low < 0)
        {
            return std::nullopt;
        }
        result.sha256[i] = static_cast<uint8_t>((high << 4) | low);
    }
    return result;
}
