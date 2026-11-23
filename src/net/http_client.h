#pragma once

#include <cstdint>
#include <string>

constexpr int HTTP_STATUS_OK = 200;
constexpr int HTTP_STATUS_NOT_FOUND = 404;

struct HttpResponse
{
    int status;
    std::string body;
};

HttpResponse httpGet(const std::string& url, uint32_t timeoutMs);
