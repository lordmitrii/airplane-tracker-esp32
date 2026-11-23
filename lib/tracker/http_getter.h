#pragma once

#include <string>

constexpr int HTTP_STATUS_OK = 200;
constexpr int HTTP_STATUS_NOT_FOUND = 404;

struct HttpResponse
{
    int status;
    std::string body;
};

class HttpGetter
{
public:
    virtual ~HttpGetter() = default;

    virtual HttpResponse get(const std::string& url) = 0;
};
