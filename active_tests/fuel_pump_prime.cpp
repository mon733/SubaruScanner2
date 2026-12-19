#include "active_tests/fuel_pump_prime.h"

#include "protocol/obd2.h"

#include <chrono>
#include <iostream>
#include <thread>

namespace active_tests
{
    namespace
    {
        constexpr uint32_t kEngineRequest = protocol::obd2::kEngineRequest;   // 0x7E0
        constexpr uint32_t kEngineReply = protocol::obd2::kEngineReply;      // 0x7E8

        constexpr uint8_t kRoutineControl = 0x31;
        constexpr uint8_t kStart = 0x01;
        constexpr uint8_t kStop = 0x02;
        constexpr uint8_t kRequestResults = 0x03;
        constexpr uint8_t kRoutineIdHi = 0x40;
        constexpr uint8_t kRoutineIdLo = 0x03;

        const common::Bytes kStartFrame{ kRoutineControl, kStart, kRoutineIdHi, kRoutineIdLo };
        const common::Bytes kStopFrame{ kRoutineControl, kStop, kRoutineIdHi, kRoutineIdLo };
        const common::Bytes kPollFrame{ kRoutineControl, kRequestResults, kRoutineIdHi, kRoutineIdLo };

        bool sameRoutine(const common::Bytes& payload)
        {
            return payload.size() >= 4 && payload[0] == kRoutineControl &&
                payload[2] == kRoutineIdHi && payload[3] == kRoutineIdLo;
        }
    }

    bool FuelPumpPrimePolicy::allows(const transport::Message& message, uint8_t& service) const
    {
        service = message.payload.empty() ? 0 : message.payload[0];
        if (message.id != kEngineRequest)
            return false;
        return message.payload == kStartFrame || message.payload == kStopFrame ||
               message.payload == kPollFrame;
    }

    ActiveTestInfo FuelPumpPrimeTest::info() const
    {
        return { "fuel pump prime", "engine",
            "Runs the engine ECU's fuel pump prime routine (UDS routine 0x4003) for a few "
            "seconds, then stops it. Captured from a licensed Select Monitor session." };
    }

    std::string FuelPumpPrimeTest::preconditions() const
    {
        return
            "- Engine OFF, ignition ON, car in park, parking brake set.\n"
            "- Nobody near the fuel tank/lines; this runs the real fuel pump briefly.\n"
            "- Battery charger connected is recommended for a long session, not required for this.\n"
            "- You will hear the pump run for a few seconds, same as a normal key-on prime cycle.";
    }

    bool FuelPumpPrimeTest::run(protocol::DiagClient& client, int maxSeconds)
    {
        using Clock = std::chrono::steady_clock;

        std::cout << "Starting fuel pump prime routine (0x7E0: 31 01 40 03)...\n";
        common::Bytes reply;
        protocol::Result result = client.request(kEngineRequest, kEngineReply, kStartFrame, 1000, reply);
        if (result != protocol::Result::Ok || !sameRoutine(reply) || reply[1] != kStart) {
            std::cout << "  Start did not get a matching positive reply. Not proceeding.\n";
            return false;
        }
        std::cout << "  Started.\n";

        const auto deadline = Clock::now() + std::chrono::seconds(maxSeconds);
        bool stoppedItself = false;
        while (Clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds(300));

            reply.clear();
            result = client.request(kEngineRequest, kEngineReply, kPollFrame, 500, reply);
            if (result != protocol::Result::Ok || !sameRoutine(reply) || reply[1] != kRequestResults) {
                std::cout << "  Lost contact while polling. Sending stop anyway.\n";
                break;
            }
            const uint8_t status = reply.size() >= 6 ? reply[5] : 0xFF;
            std::cout << "  status: " << (status == 0x01 ? "running" : status == 0x02 ? "stopped" : "unknown")
                << " (raw 0x" << std::hex << int(status) << std::dec << ")\n";
            if (status == 0x02) {
                stoppedItself = true;
                break;
            }
        }

        if (!stoppedItself) {
            std::cout << "Sending stop (0x7E0: 31 02 40 03)...\n";
            reply.clear();
            result = client.request(kEngineRequest, kEngineReply, kStopFrame, 1000, reply);
            if (result != protocol::Result::Ok || !sameRoutine(reply) || reply[1] != kStop) {
                std::cout << "  WARNING: stop did not get a matching positive reply. The pump may "
                    "still be running -- check and, if needed, cycle the ignition off and on.\n";
                return false;
            }
            std::cout << "  Stopped.\n";
        }

        return true;
    }
}
