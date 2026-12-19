#include "common/bytes.h"

#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace common
{
    std::string toHex(const uint8_t* data, size_t size)
    {
        std::ostringstream out;
        out << std::uppercase << std::hex << std::setfill('0');
        for (size_t i = 0; i < size; ++i) {
            if (i != 0)
                out << ' ';
            out << std::setw(2) << static_cast<int>(data[i]);
        }
        return out.str();
    }

    std::string hex(unsigned value, int width)
    {
        std::ostringstream out;
        out << std::uppercase << std::hex << std::setfill('0') << std::setw(width) << value;
        return out.str();
    }

    std::string toAscii(const uint8_t* data, size_t size)
    {
        std::string text;
        for (size_t i = 0; i < size; ++i)
            text += (data[i] >= 0x20 && data[i] < 0x7F) ? static_cast<char>(data[i]) : '.';
        return text;
    }

    bool parseHex(const std::string& token, unsigned& value)
    {
        if (token.empty() || !std::isxdigit(static_cast<unsigned char>(token[0])))
            return false;

        char* end = nullptr;
        const unsigned long parsed = std::strtoul(token.c_str(), &end, 16);
        if (*end != '\0' || parsed > 0xFFFFFFFFul)
            return false;

        value = static_cast<unsigned>(parsed);
        return true;
    }
}
