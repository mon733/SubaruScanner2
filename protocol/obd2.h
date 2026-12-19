#pragma once

#include <cstdint>

// SAE J1979 / ISO 15031 (OBD-II) addressing and services.
namespace protocol::obd2
{
    constexpr uint8_t kShowCurrentData = 0x01;
    constexpr uint8_t kReadStoredCodes = 0x03;
    constexpr uint8_t kVehicleInformation = 0x09;

    constexpr uint32_t kFunctionalRequest = 0x7DF;      // broadcast to every OBD-II module

    constexpr uint32_t kEngineRequest = 0x7E0;
    constexpr uint32_t kEngineReply = 0x7E8;
    constexpr uint32_t kTransmissionRequest = 0x7E1;
    constexpr uint32_t kTransmissionReply = 0x7E9;

    // Diagnostic addresses live in 0x700-0x7FF; everything below is ordinary bus traffic.
    constexpr uint32_t kFirstDiagnosticId = 0x700;
    constexpr uint32_t kLastDiagnosticId = 0x7FF;
}
