#include "net/http_client.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include <new>
#include <utility>

namespace
{
    constexpr int TRANSPORT_ERROR = -1;
    constexpr int OUT_OF_MEMORY = -2;

    std::string readBody(HTTPClient& http)
    {
        const String payload = http.getString();
        return std::string(payload.c_str(), payload.length());
    }
}  // namespace

EspHttpGetter::EspHttpGetter(uint32_t timeoutMs) : timeoutMs_(timeoutMs) {}

HttpResponse EspHttpGetter::get(const std::string& url)
{
    WiFiClientSecure client;
    client.setInsecure();  // TODO: add certificates

    HTTPClient http;
    http.setTimeout(timeoutMs_);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    if (!http.begin(client, url.c_str()))
    {
        return {TRANSPORT_ERROR, ""};
    }

    const int status = http.GET();
    if (status <= 0)
    {
        Serial.printf("request failed: %s\r\n", HTTPClient::errorToString(status).c_str());
        http.end();
        return {status, ""};
    }

    try
    {
        std::string body = readBody(http);
        http.end();
        return {status, std::move(body)};
    }
    catch (const std::bad_alloc&)
    {
        Serial.printf("out of memory reading response (max free block %u)\r\n",
                      static_cast<unsigned>(ESP.getMaxAllocHeap()));
        http.end();
        return {OUT_OF_MEMORY, ""};
    }
}
