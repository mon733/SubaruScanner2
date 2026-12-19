#include "ui/measure.h"

#include "ui/keyboard.h"
#include "vehicle/registry.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <thread>

namespace ui
{
    namespace
    {
        constexpr int kReplyTimeoutMs = 400;

        protocol::Result query(protocol::DiagClient& client, const vehicle::Measurement& m,
            std::vector<int>& data)
        {
            if (m.did == 0)
                return client.queryPid(m.pid, kReplyTimeoutMs, data);

            const vehicle::ModuleInfo* module = vehicle::findModule(m.module);
            if (module == nullptr)
                return protocol::Result::NoReply;
            return client.readDid(module->request, module->reply, m.did, kReplyTimeoutMs, data);
        }

        std::string moduleDescription(const vehicle::Measurement& m)
        {
            const vehicle::ModuleInfo* module = vehicle::findModule(m.module);
            return module ? module->description : m.module;
        }
    }

    void printMeasurementList()
    {
        std::cout << "\nAvailable measurements (type any name):\n";
        for (const vehicle::Measurement& m : vehicle::measurements()) {
            std::cout << "  " << std::left << std::setw(26) << m.label << " ->";
            for (const std::string& name : m.names)
                std::cout << " \"" << name << "\"";
            std::cout << "\n";
        }
        std::cout << std::right;
    }

    void stream(protocol::DiagClient& client, const vehicle::Measurement& m)
    {
        using Clock = std::chrono::steady_clock;
        const std::chrono::milliseconds interval(500);

        std::cout << "\nStreaming " << m.label << " every 500 ms. Press any key to stop.\n";

        Clock::time_point next = Clock::now();
        bool stop = false;
        int silent = 0;              // consecutive "no reply" results
        bool triedRecovery = false;  // only reset once per stream

        while (!stop) {
            std::vector<int> data;
            const protocol::Result result = query(client, m, data);

            if (result == protocol::Result::Error) {
                std::cout << "Communication error. Status: " << client.lastStatus()
                    << "  " << client.lastError() << "\n";
                break;
            }

            if (result == protocol::Result::NoReply) {
                if (m.did != 0)
                    std::cout << m.label << ": no valid reply from the " << moduleDescription(m) << " computer\n";
                else
                    std::cout << m.label << ": no reply (this PID may not be supported)\n";

                if (++silent >= 3 && !triedRecovery) {
                    triedRecovery = true;
                    std::cout << "No replies for 3 tries; trying a cable reset.\n";
                    client.recover();
                    silent = 0;
                }
            }
            else if (data.size() < m.minBytes) {
                silent = 0;
                std::cout << m.label << ": reply too short\n";
            }
            else {
                silent = 0;
                std::cout << m.label << ": " << std::fixed << std::setprecision(1)
                    << m.convert(data) << " " << m.unit;
                if (m.did != 0)
                    std::cout << "   (raw " << data[0] << ")";
                std::cout << "\n";
            }

            // Wait for the next 500 ms tick, watching the keyboard.
            next += interval;
            while (Clock::now() < next) {
                if (keyPressed()) {
                    stop = true;
                    break;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }

        std::cout << "Stopped. (cleared " << client.drainRx() << " unread frames)\n";
    }
}
