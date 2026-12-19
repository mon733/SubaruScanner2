#pragma once

#include "active_tests/active_test.h"

// Fuel pump prime routine, engine ECU (0x7E0 -> 0x7E8), UDS routine control (service 0x31),
// routine ID 0x4003. Captured directly from a licensed Subaru Select Monitor session via
// the logging J2534 proxy (j2534_proxy/) -- nothing here is guessed.
//
// Observed sequence, verbatim:
//   start : 31 01 40 03  ->  71 01 40 03
//   poll  : 31 03 40 03  ->  71 03 40 03 00 01   (00 01 = running)
//   stop  : 31 02 40 03  ->  71 02 40 03
//   poll  : 31 03 40 03  ->  71 03 40 03 00 02   (00 02 = stopped)
//
// This test only ever sends these three exact byte sequences to 0x7E0. Its policy
// (FuelPumpPrimePolicy) allows nothing else, and a fresh GuardedTransport/DiagClient built
// from that policy is what actually runs it -- see active_tests/README.md for why.
namespace active_tests
{
    // Allows exactly the three captured routine-control frames to 0x7E0 and nothing else.
    class FuelPumpPrimePolicy final : public protocol::IRequestPolicy
    {
    public:
        bool allows(const transport::Message& message, uint8_t& service) const override;
        const char* name() const override { return "fuel pump prime test"; }
    };

    class FuelPumpPrimeTest final : public IActiveTest
    {
    public:
        ActiveTestInfo info() const override;
        const protocol::IRequestPolicy& policy() const override { return policy_; }
        std::string preconditions() const override;

        // Sends start, polls a few times (printing the running/stopped status each time),
        // then sends stop. Runs for at most maxSeconds, or until the module itself reports
        // stopped (result byte 0x02), whichever comes first. Returns false on any transport
        // error or if the stop handshake does not come back positive, in which case the
        // caller should treat the car as still possibly running the pump and investigate.
        bool run(protocol::DiagClient& client) override { return run(client, 2); }
        bool run(protocol::DiagClient& client, int maxSeconds);

    private:
        FuelPumpPrimePolicy policy_;
    };
}
