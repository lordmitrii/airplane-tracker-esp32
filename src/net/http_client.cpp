#include "net/http_client.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

namespace
{
    constexpr int TRANSPORT_ERROR = -1;
}  // namespace

HttpResponse httpGet(const std::string& url, uint32_t timeoutMs)
{
    WiFiClientSecure client;
    client.setInsecure();  // TODO: add certificates

    HTTPClient http;
    http.setTimeout(timeoutMs);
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

    const std::string body = http.getString().c_str();
    http.end();
    return {status, body};
}
