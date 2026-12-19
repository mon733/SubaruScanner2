#pragma once

#include "active_tests/active_test.h"

// Radiator fan test, engine ECU (0x7E0 -> 0x7E8), UDS routine control (service 0x31),
// routine ID 0x4003. Captured directly from the "Fan" entry in a licensed Subaru Select
// Monitor session, via the logging J2534 proxy (j2534_proxy/) -- nothing here is guessed.
//
// Observed sequence, verbatim:
//   start : 31 01 40 03  ->  71 01 40 03
//   poll  : 31 03 40 03  ->  71 03 40 03 00 01   (00 01 = running)
//   stop  : 31 02 40 03  ->  71 02 40 03
//   poll  : 31 03 40 03  ->  71 03 40 03 00 02   (00 02 = stopped)
//
// FanTestPolicy allows the three routine-control frames to 0x7E0 plus level-1 UDS 0x27
// seed/key frames (27 01 and 27 02 <4-byte key>) over a fresh GuardedTransport/DiagClient.
namespace active_tests
{
    // Allows the three routine-control frames to 0x7E0 plus level-1 UDS 0x27 seed/key
    // frames (27 01 and 27 02 <4-byte key>) for security unlock.
    class FanTestPolicy final : public protocol::IRequestPolicy
    {
    public:
        bool allows(const transport::Message& message, uint8_t& service) const override;
        const char* name() const override { return "fan test"; }
    };

    class FanTest final : public IActiveTest
    {
    public:
        ActiveTestInfo info() const override;
        const protocol::IRequestPolicy& policy() const override { return policy_; }
        std::string preconditions() const override;

        // Unlocks security access (0x27), sends start, polls a few times (printing the
        // running/stopped status each time), then sends stop. Runs for at most maxSeconds,
        // or until the module itself reports stopped (result byte 0x02), whichever comes first.
        // Returns false on any transport error, security failure, or if the stop handshake
        // does not come back positive.
        bool run(protocol::DiagClient& client) override { return run(client, 2); }
        bool run(protocol::DiagClient& client, int maxSeconds);

    private:
        FanTestPolicy policy_;
    };
}
