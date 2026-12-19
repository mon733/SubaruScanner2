#include "active_tests/fan_test.h"

#include "common/bytes.h"
#include "protocol/obd2.h"
#include "protocol/security_access.h"
#include "protocol/uds.h"

#include <chrono>
#include <iostream>
#include <thread>

namespace active_tests
{
    namespace
    {
        constexpr uint32_t kEngineRequest = protocol::obd2::kEngineRequest;   // 0x7E0
        constexpr uint32_t kEngineReply = protocol::obd2::kEngineReply;      // 0x7E8

        constexpr uint8_t kSecurityAccess = protocol::uds::kSecurityAccess;  // 0x27
        constexpr uint8_t kRequestSeed = 0x01;
        constexpr uint8_t kSendKey = 0x02;
        constexpr size_t kSeedKeyLen = 4;

        constexpr uint8_t kRoutineControl = 0x31;
        constexpr uint8_t kStart = 0x01;
        constexpr uint8_t kStop = 0x02;
        constexpr uint8_t kRequestResults = 0x03;
        constexpr uint8_t kRoutineIdHi = 0x40;
        constexpr uint8_t kRoutineIdLo = 0x03;

        const common::Bytes kSeedFrame{ kSecurityAccess, kRequestSeed };
        const common::Bytes kStartFrame{ kRoutineControl, kStart, kRoutineIdHi, kRoutineIdLo };
        const common::Bytes kStopFrame{ kRoutineControl, kStop, kRoutineIdHi, kRoutineIdLo };
        const common::Bytes kPollFrame{ kRoutineControl, kRequestResults, kRoutineIdHi, kRoutineIdLo };

        bool sameRoutine(const common::Bytes& payload)
        {
            return payload.size() >= 4 && payload[0] == kRoutineControl &&
                payload[2] == kRoutineIdHi && payload[3] == kRoutineIdLo;
        }
    }

    bool FanTestPolicy::allows(const transport::Message& message, uint8_t& service) const
    {
        service = message.payload.empty() ? 0 : message.payload[0];
        if (message.id != kEngineRequest)
            return false;

        const common::Bytes& p = message.payload;
        if (p == kStartFrame || p == kStopFrame || p == kPollFrame || p == kSeedFrame)
            return true;

        return p.size() == 2 + kSeedKeyLen &&
            p[0] == kSecurityAccess &&
            p[1] == kSendKey;
    }

    ActiveTestInfo FanTest::info() const
    {
        return { "fan", "engine",
            "Unlocks engine security access (UDS 0x27) and runs the engine ECU's radiator "
            "fan test (UDS routine 0x4003) for a few seconds, then stops it. Captured from "
            "the \"Fan\" entry in a licensed Select Monitor session." };
    }

    std::string FanTest::preconditions() const
    {
        return
            "- Engine OFF, ignition ON, car in park, parking brake set.\n"
            "- Keep hands, hair, tools and loose items clear of the fan -- it runs for real.\n"
            "- Battery charger connected is recommended for a long session, not required for this.\n"
            "- You will hear/see the radiator fan spin up for a few seconds, then stop.";
    }

    bool FanTest::run(protocol::DiagClient& client, int maxSeconds)
    {
        using Clock = std::chrono::steady_clock;

        std::cout << "Requesting security seed (0x7E0: 27 01)...\n";
        common::Bytes reply;
        protocol::Result result = client.request(kEngineRequest, kEngineReply, kSeedFrame, 1000, reply);
        if (result != protocol::Result::Ok || reply.size() != 2 + kSeedKeyLen ||
            reply[0] != kSecurityAccess + protocol::uds::kPositiveResponseOffset ||
            reply[1] != kRequestSeed) {
            std::cout << "  Seed request did not get a valid 4-byte seed. Not proceeding.\n";
            if (result == protocol::Result::Ok)
                std::cout << "  ECU replied: " << common::toHex(reply) << "\n";
            else if (result == protocol::Result::NoReply)
                std::cout << "  (no reply at all)\n";
            else
                std::cout << "  (transport error: " << client.lastError() << ")\n";
            return false;
        }

        const common::Bytes seed(reply.begin() + 2, reply.end());
        const common::Bytes key = protocol::computeEngineKey(seed);
        if (key.size() != kSeedKeyLen) {
            std::cout << "  Failed to compute security key from seed.\n";
            return false;
        }

        common::Bytes keyFrame{ kSecurityAccess, kSendKey };
        keyFrame.insert(keyFrame.end(), key.begin(), key.end());

        reply.clear();
        std::cout << "Sending security key (0x7E0: " << common::toHex(keyFrame) << ")...\n";
        result = client.request(kEngineRequest, kEngineReply, keyFrame, 1000, reply);
        if (result != protocol::Result::Ok || reply.size() < 2 ||
            reply[0] != kSecurityAccess + protocol::uds::kPositiveResponseOffset ||
            reply[1] != kSendKey) {
            std::cout << "  Security key was not accepted. Not proceeding.\n";
            if (result == protocol::Result::Ok)
                std::cout << "  ECU replied: " << common::toHex(reply) << "\n";
            else if (result == protocol::Result::NoReply)
                std::cout << "  (no reply at all)\n";
            else
                std::cout << "  (transport error: " << client.lastError() << ")\n";
            return false;
        }
        std::cout << "  Security access granted.\n";

        reply.clear();
        std::cout << "Starting fan test routine (0x7E0: 31 01 40 03)...\n";
        result = client.request(kEngineRequest, kEngineReply, kStartFrame, 1000, reply);
        if (result != protocol::Result::Ok || !sameRoutine(reply) || reply[1] != kStart) {
            std::cout << "  Start did not get a matching positive reply. Not proceeding.\n";
            if (result == protocol::Result::Ok)
                std::cout << "  ECU replied: " << common::toHex(reply) << "\n";
            else if (result == protocol::Result::NoReply)
                std::cout << "  (no reply at all)\n";
            else
                std::cout << "  (transport error: " << client.lastError() << ")\n";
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
                std::cout << "  WARNING: stop did not get a matching positive reply. The fan may "
                    "still be running -- check and, if needed, cycle the ignition off and on.\n";
                return false;
            }
            std::cout << "  Stopped.\n";
        }

        return true;
    }
}
