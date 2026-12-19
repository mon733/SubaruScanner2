#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace common
{
    using Bytes = std::vector<uint8_t>;

    // "7E 00" (upper-case hex, single spaces, no trailing space)
    std::string toHex(const uint8_t* data, size_t size);
    inline std::string toHex(const Bytes& bytes) { return toHex(bytes.data(), bytes.size()); }

    // One value as upper-case hex, zero padded to `width` digits: hex(0xF197, 4) == "F197"
    std::string hex(unsigned value, int width);

    // Printable ASCII as is, everything else as '.'
    std::string toAscii(const uint8_t* data, size_t size);

    // Parses a hexadecimal token such as "7e1" or "0xF190". Rejects empty or malformed text.
    bool parseHex(const std::string& token, unsigned& value);
}
