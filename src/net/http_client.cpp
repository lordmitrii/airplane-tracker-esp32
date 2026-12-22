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
    constexpr size_t STREAM_BUFFER_BYTES = 256;

    class NetworkSource : public ByteSource
    {
    public:
        NetworkSource(Client& client, uint32_t timeoutMs) : client_(client), timeoutMs_(timeoutMs) {}

        int read() override
        {
            if (position_ == length_ && !refill())
            {
                return -1;
            }
            return buffer_[position_++];
        }

    private:
        bool refill()
        {
            const uint32_t startMs = millis();
            while (millis() - startMs < timeoutMs_)
            {
                const int count = client_.read(buffer_, sizeof(buffer_));
                if (count > 0)
                {
                    length_ = static_cast<size_t>(count);
                    position_ = 0;
                    return true;
                }
                if (!client_.connected())
                {
                    break;
                }
                delay(1);
            }
            return false;
        }

        Client& client_;
        uint32_t timeoutMs_;
        uint8_t buffer_[STREAM_BUFFER_BYTES];
        size_t length_ = 0;
        size_t position_ = 0;
    };

    class Request
    {
    public:
        Request(const std::string& url, uint32_t timeoutMs)
        {
            client_.setInsecure();  // TODO: add certificates
            http_.setTimeout(timeoutMs);
            http_.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
            http_.useHTTP10(true);
            isOpen_ = http_.begin(client_, url.c_str());
        }

        ~Request()
        {
            http_.end();
        }

        int send()
        {
            if (!isOpen_)
            {
                return TRANSPORT_ERROR;
            }
            const int status = http_.GET();
            if (status <= 0)
            {
                Serial.printf("request failed: %s\r\n", HTTPClient::errorToString(status).c_str());
            }
            return status;
        }

        HTTPClient& http()
        {
            return http_;
        }

    private:
        WiFiClientSecure client_;
        HTTPClient http_;
        bool isOpen_ = false;
    };

    std::string readBody(HTTPClient& http)
    {
        const String payload = http.getString();
        return std::string(payload.c_str(), payload.length());
    }
}  // namespace

EspHttpGetter::EspHttpGetter(uint32_t timeoutMs) : timeoutMs_(timeoutMs) {}

HttpResponse EspHttpGetter::get(const std::string& url)
{
    Request request(url, timeoutMs_);
    const int status = request.send();
    if (status <= 0)
    {
        return {status, ""};
    }

    try
    {
        std::string body = readBody(request.http());
        return {status, std::move(body)};
    }
    catch (const std::bad_alloc&)
    {
        Serial.printf("out of memory reading response (max free block %u)\r\n",
                      static_cast<unsigned>(ESP.getMaxAllocHeap()));
        return {OUT_OF_MEMORY, ""};
    }
}

int EspHttpGetter::stream(const std::string& url, const BodyConsumer& consume)
{
    Request request(url, timeoutMs_);
    const int status = request.send();
    if (status != HTTP_STATUS_OK)
    {
        return status;
    }

    try
    {
        NetworkSource source(request.http().getStream(), timeoutMs_);
        consume(source);
    }
    catch (const std::bad_alloc&)
    {
        Serial.println("out of memory parsing response");
        return OUT_OF_MEMORY;
    }
    return status;
}
