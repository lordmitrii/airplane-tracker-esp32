#pragma once

#include <cstddef>
#include <string>

class ByteSource
{
public:
    virtual ~ByteSource() = default;

    virtual int read() = 0;

    size_t readBytes(char* buffer, size_t length)
    {
        size_t count = 0;
        while (count < length)
        {
            const int byte = read();
            if (byte < 0)
            {
                break;
            }
            buffer[count++] = static_cast<char>(byte);
        }
        return count;
    }
};

class StringSource : public ByteSource
{
public:
    explicit StringSource(const std::string& text) : text_(text) {}

    int read() override
    {
        if (position_ >= text_.size())
        {
            return -1;
        }
        return static_cast<unsigned char>(text_[position_++]);
    }

private:
    const std::string& text_;
    size_t position_ = 0;
};
