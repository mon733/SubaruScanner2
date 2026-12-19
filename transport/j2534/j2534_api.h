#pragma once

// Thin wrapper around a vendor's J2534 PassThru DLL (found through the registry).
// Windows only. Nothing here decides what may be sent; that is protocol/request_policy.h.

#ifndef NOMINMAX
#define NOMINMAX            // keep windows.h from defining min/max macros (they break std::min/std::max)
#endif
#include <windows.h>

#include <string>
#include <vector>

namespace J2534
{
    using ULONG32J = unsigned long;

    // J2534 protocol identifiers
    constexpr ULONG32J CAN = 5;
    constexpr ULONG32J ISO15765 = 6;

    // J2534 filter types
    constexpr ULONG32J PASS_FILTER = 1;
    constexpr ULONG32J BLOCK_FILTER = 2;
    constexpr ULONG32J FLOW_CONTROL_FILTER = 3;

    // J2534 return codes
    constexpr long STATUS_NOERROR = 0x00;
    constexpr long ERR_TIMEOUT = 0x09;
    constexpr long ERR_BUFFER_EMPTY = 0x10;

    struct PASSTHRU_MSG
    {
        ULONG32J ProtocolID;
        ULONG32J RxStatus;
        ULONG32J TxFlags;
        ULONG32J Timestamp;
        ULONG32J DataSize;
        ULONG32J ExtraDataIndex;
        unsigned char Data[4128];
    };

    // Device management
    bool Initialize();
    void Shutdown();
    bool IsConnected();

    // Protocol connection
    bool Connect(ULONG32J protocol, ULONG32J baudRate);
    void Disconnect();

    // Message communication
    bool WriteMessage(const PASSTHRU_MSG& msg);

    bool ReadMessages(
        std::vector<PASSTHRU_MSG>& messages,
        ULONG32J maxMessages = 10,
        ULONG32J timeout = 100
    );

    // ISO15765 channel: responseId = ECU reply CAN ID, requestId = our request ID
    // (the one flow control frames are sent to).
    bool StartPassFilter(ULONG32J& filterID, ULONG32J responseId, ULONG32J requestId);
    void StopFilter(ULONG32J filterID);

    // Device information
    std::string GetFirmwareVersion();
    std::string GetDllVersion();
    std::string GetApiVersion();

    // Diagnostic information
    long GetLastStatus();
    std::string GetLastError();
}
