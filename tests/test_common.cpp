#include "test_framework.h"

#include "common/bytes.h"
#include "common/text.h"

int main()
{
    using namespace common;

    // hex formatting
    const Bytes data = { 0x7E, 0x00, 0x0A };
    CHECK_EQ(toHex(data), std::string("7E 00 0A"));
    CHECK_EQ(toHex(Bytes{}), std::string(""));
    CHECK_EQ(hex(0xF197, 4), std::string("F197"));
    CHECK_EQ(hex(0x7, 4), std::string("0007"));
    CHECK_EQ(hex(0x7E0, 3), std::string("7E0"));

    // ASCII column: printable as is, everything else '.'
    const Bytes text = { 'C', 'V', 'T', 0x00, 0x7F, ' ' };
    CHECK_EQ(toAscii(text.data(), text.size()), std::string("CVT.. "));

    // hex parsing
    unsigned v = 0;
    CHECK(parseHex("7e1", v) && v == 0x7E1);
    CHECK(parseHex("F190", v) && v == 0xF190);
    CHECK(parseHex("0", v) && v == 0);
    CHECK(!parseHex("", v));
    CHECK(!parseHex("zz", v));
    CHECK(!parseHex("12g", v));
    CHECK(!parseHex("-5", v));
    CHECK(!parseHex(" 5", v));

    // command-line normalising and splitting
    CHECK_EQ(normalize("  Raw   7E1\t22 F1  90 \r\n"), std::string("raw 7e1 22 f1 90"));
    CHECK_EQ(normalize("   "), std::string(""));
    CHECK_EQ(split("raw 7e1 22").size(), size_t(3));
    CHECK(split("").empty());
    return TEST_RESULT();
}
