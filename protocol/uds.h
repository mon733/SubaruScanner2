#pragma once

#include <cstdint>

// ISO 14229 (UDS) constants used by this program.
namespace protocol::uds
{
    constexpr uint8_t kDiagnosticSessionControl = 0x10;
    constexpr uint8_t kReadDtcInformation = 0x19;
    constexpr uint8_t kReadDataByIdentifier = 0x22;
    constexpr uint8_t kSecurityAccess = 0x27;
    constexpr uint8_t kTesterPresent = 0x3E;

    constexpr uint8_t kPositiveResponseOffset = 0x40;   // positive reply SID = request SID + 0x40
    constexpr uint8_t kNegativeResponse = 0x7F;         // 7F <request SID> <code>

    // Negative response codes
    constexpr uint8_t kNrcServiceNotSupported = 0x11;
    constexpr uint8_t kNrcRequestOutOfRange = 0x31;     // identifier not supported
    constexpr uint8_t kNrcSecurityAccessDenied = 0x33;
    constexpr uint8_t kNrcInvalidKey = 0x35;
    constexpr uint8_t kNrcExceededNumberOfAttempts = 0x36;
    constexpr uint8_t kNrcRequiredTimeDelayNotExpired = 0x37;
    constexpr uint8_t kNrcResponsePending = 0x78;
    constexpr uint8_t kNrcServiceNotSupportedInSession = 0x7F;
}
