#pragma once

#include <functional>
#include <string>

#include "byte_source.h"

constexpr int HTTP_STATUS_OK = 200;
constexpr int HTTP_STATUS_NOT_FOUND = 404;

struct HttpResponse
{
    int status;
    std::string body;
};

using BodyConsumer = std::function<void(ByteSource& body)>;

class HttpGetter
{
public:
    virtual ~HttpGetter() = default;

    virtual HttpResponse get(const std::string& url) = 0;

    virtual int stream(const std::string& url, const BodyConsumer& consume)
    {
        const HttpResponse response = get(url);
        if (response.status == HTTP_STATUS_OK)
        {
            StringSource body(response.body);
            consume(body);
        }
        return response.status;
    }
};
