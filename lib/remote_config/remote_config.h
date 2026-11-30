#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

constexpr size_t MAX_REMOTE_CONFIG_BYTES = 1024;
constexpr size_t MAX_IDLE_TEXT_LENGTH = 60;
constexpr int MIN_BRIGHTNESS = 1;
constexpr int MAX_BRIGHTNESS = 100;

struct RemoteConfig
{
    std::string idleText;
    int brightness;
    uint32_t accentColor;
};

bool operator==(const RemoteConfig& left, const RemoteConfig& right);

RemoteConfig defaultRemoteConfig();

std::optional<RemoteConfig> parseRemoteConfig(const std::string& json);
