#pragma once

#include <cstdint>

#include "http_getter.h"

class EspHttpGetter : public HttpGetter
{
public:
    explicit EspHttpGetter(uint32_t timeoutMs);

    HttpResponse get(const std::string& url) override;

private:
    uint32_t timeoutMs_;
};
