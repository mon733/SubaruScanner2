#include "ui/diag_commands.h"

#include "common/bytes.h"
#include "protocol/obd2.h"
#include "protocol/uds.h"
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
        using common::Bytes;
        using protocol::DiagClient;
        using protocol::Result;
        using Args = std::vector<std::string>;

        // A request ID and the ID its replies come from.
        struct Target
        {
            uint32_t request = 0;
            uint32_t reply = 0;
        };

        bool isDiagnosticId(uint32_t id)
        {
            return id >= protocol::obd2::kFirstDiagnosticId && id <= protocol::obd2::kLastDiagnosticId;
        }

        void sleepMs(int ms)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }

        void printReply(const Bytes& reply)
        {
            std::cout << "  " << common::toHex(reply);
            if (reply.size() >= 3 && reply[0] == protocol::uds::kNegativeResponse)
                std::cout << "  (negative: service 0x" << common::hex(reply[1], 2)
                    << ", code 0x" << common::hex(reply[2], 2) << ")";
            std::cout << "\n";
        }

        void printResult(DiagClient& client, Result result, const Bytes& reply, const char* silentText)
        {
            if (result == Result::Ok)
                printReply(reply);
            else if (result == Result::NoReply)
                std::cout << silentText;
            else
                std::cout << "  error: " << client.lastError() << "\n";
        }

        // Reads a module name ("airbag") or a request ID ("780") from args[index] and advances.
        // After a request ID, a reply ID may follow (three hex digits in 0x700-0x7FF, only when
        // allowed); otherwise the reply is expected 8 above the request.
        bool parseTarget(const Args& args, size_t& index, bool allowExplicitReply, Target& target)
        {
            if (index >= args.size())
                return false;

            const std::string& token = args[index];

            if (const vehicle::ModuleInfo* module = vehicle::findModule(token)) {
                target.request = module->request;
                target.reply = module->reply;
                ++index;
                return true;
            }

            unsigned request = 0;
            if (!common::parseHex(token, request) || !isDiagnosticId(request) ||
                request == protocol::obd2::kFunctionalRequest) {
                std::cout << "Unknown module or request ID: " << token
                    << " (type \"modules\" for the list; IDs must be in 0x700-0x7FF)\n";
                return false;
            }
            ++index;

            unsigned reply = request + 8;
            if (allowExplicitReply && index < args.size() && args[index].size() == 3) {
                unsigned explicitReply = 0;
                if (common::parseHex(args[index], explicitReply) && isDiagnosticId(explicitReply)) {
                    reply = explicitReply;
                    ++index;
                }
            }

            if (!isDiagnosticId(reply)) {
                std::cout << "No reply ID in 0x700-0x7FF for request 0x" << common::hex(request, 3) << "\n";
                return false;
            }

            target.request = request;
            target.reply = reply;
            return true;
        }

        // --- tcm / raw -----------------------------------------------------------------

        void cmdTcm(DiagClient& client, const Args&)
        {
            Bytes reply;
            const Result result = client.requestWithRecovery(
                protocol::obd2::kTransmissionRequest, protocol::obd2::kTransmissionReply,
                { protocol::obd2::kShowCurrentData, 0x00 }, 500, reply);
            printResult(client, result, reply, "  no reply from TCM\n");
        }

        // raw airbag 22 f1 97   |   raw 7e1 22 10 d2   |   raw 753 75b 3e 00
        void cmdRaw(DiagClient& client, const Args& args)
        {
            const char* usage = "Usage: raw <module|id> [replyId] <hex bytes...>   e.g. raw airbag 22 f1 97\n";
            size_t i = 0;
            Target target;
            if (args.empty()) {
                std::cout << usage;
                return;
            }
            if (!parseTarget(args, i, true, target))
                return;

            Bytes payload;
            for (; i < args.size(); ++i) {
                unsigned value = 0;
                if (!common::parseHex(args[i], value) || value > 0xFF) {
                    std::cout << "Bad byte: " << args[i] << "\n" << usage;
                    return;
                }
                payload.push_back(static_cast<uint8_t>(value));
            }
            if (payload.empty()) {
                std::cout << "No payload\n" << usage;
                return;
            }

            DiagClient::ScopedPair filter(client, target.request, target.reply);
            if (!filter.ok()) {
                std::cout << "Could not add a receive filter for that pair: " << client.lastError() << "\n";
                return;
            }

            // Engine and CVT requests reset a stuck cable and retry; other modules just report.
            const bool resetsCable = target.request == protocol::obd2::kEngineRequest ||
                                     target.request == protocol::obd2::kTransmissionRequest;
            Bytes reply;
            const Result result = resetsCable
                ? client.requestWithRecovery(target.request, target.reply, payload, 500, reply)
                : client.request(target.request, target.reply, payload, 500, reply);
            printResult(client, result, reply, "  no reply\n");
        }

        // --- dids ----------------------------------------------------------------------

        void printDid(unsigned did, const Bytes& reply)
        {
            std::cout << common::hex(did, 4) << ":";
            printReply(reply);
        }

        // dids airbag 0000 0fff: prints anything that isn't "not supported" (0x31) or silence
        void cmdDids(DiagClient& client, const Args& args)
        {
            const char* usage = "Usage: dids <module|id> <startHex> <endHex>   (reply expected at id+8, max 4096 DIDs)\n";
            size_t i = 0;
            Target target;
            unsigned first = 0;
            unsigned last = 0;

            if (args.empty()) {
                std::cout << usage;
                return;
            }
            if (!parseTarget(args, i, false, target))
                return;
            if (args.size() != i + 2 || !common::parseHex(args[i], first) ||
                !common::parseHex(args[i + 1], last) || first > 0xFFFF || last > 0xFFFF ||
                last < first || last - first > 0x0FFF) {
                std::cout << usage;
                return;
            }

            DiagClient::ScopedPair filter(client, target.request, target.reply);
            if (!filter.ok()) {
                std::cout << "Could not add a receive filter: " << client.lastError() << "\n";
                return;
            }

            std::cout << "Scanning. Press any key to stop.\n";
            for (unsigned did = first; did <= last; ++did) {
                if (keyPressed())
                    break;

                Bytes reply;
                const Result result = client.request(target.request, target.reply,
                    { protocol::uds::kReadDataByIdentifier, static_cast<uint8_t>(did >> 8), static_cast<uint8_t>(did) },
                    150, reply);

                if (result == Result::Error) {
                    std::cout << "error: " << client.lastError() << "\n";
                    break;
                }

                if (result == Result::Ok) {
                    if (reply.size() >= 3 && reply[0] == protocol::uds::kNegativeResponse) {
                        const uint8_t code = reply[2];
                        if (code == protocol::uds::kNrcServiceNotSupported ||
                            code == protocol::uds::kNrcServiceNotSupportedInSession) {
                            std::cout << "Service 0x22 not supported here (NRC 0x" << common::hex(code, 2) << "). Stopping.\n";
                            break;
                        }
                        if (code != protocol::uds::kNrcRequestOutOfRange)
                            printDid(did, reply);
                    }
                    else {
                        printDid(did, reply);
                    }
                }
                sleepMs(30);        // always, not just after a hit
            }
            std::cout << "Done.\n";
        }

        // --- probe / ident / sweep -------------------------------------------------------

        // Sends tester present to each request ID in [first, last] and returns the modules that
        // answer at ID + 8. A module that ignores tester present gets an identifier read instead.
        std::vector<Target> findModules(DiagClient& client, uint32_t first, uint32_t last)
        {
            std::vector<Target> found;
            std::cout << "Probing 0x" << common::hex(first, 3) << "-0x" << common::hex(last, 3)
                << " (any key stops)...\n";

            for (uint32_t request = first; request <= last; ++request) {
                if (keyPressed()) {
                    std::cout << "Stopped.\n";
                    break;
                }
                if (request == protocol::obd2::kFunctionalRequest)
                    continue;                       // broadcast address, not a module

                const uint32_t reply = request + 8;
                DiagClient::ScopedPair filter(client, request, reply);
                if (!filter.ok()) {
                    std::cout << "Could not add a filter for 0x" << common::hex(request, 3)
                        << ": " << client.lastError() << "\n";
                    break;
                }

                Bytes answer;
                Result result = client.request(request, reply,
                    { protocol::uds::kTesterPresent, 0x00 }, 150, answer);
                if (result == Result::NoReply) {
                    // Some modules ignore tester present. A read request still draws an answer
                    // (even a refusal counts) from anything that speaks UDS.
                    answer.clear();
                    result = client.request(request, reply, { protocol::uds::kReadDataByIdentifier, 0xF1, 0x97 },
                        150, answer);
                }

                if (result == Result::Error) {
                    std::cout << "error: " << client.lastError() << "\n";
                    break;
                }
                if (result == Result::Ok) {
                    std::cout << common::hex(request, 3) << " -> " << common::hex(reply, 3) << ":";
                    printReply(answer);
                    found.push_back({ request, reply });
                }
                sleepMs(20);
            }
            return found;
        }

        // Asks one module to identify itself: tester present, then every standard identification
        // identifier (F100-F1FF) with an ASCII column. Returns false if a key press stopped it.
        bool identModule(DiagClient& client, const Target& target)
        {
            std::cout << "\n== Module 0x" << common::hex(target.request, 3) << " -> 0x"
                << common::hex(target.reply, 3) << " ==\n";

            DiagClient::ScopedPair filter(client, target.request, target.reply);
            if (!filter.ok()) {
                std::cout << "Could not add a receive filter: " << client.lastError() << "\n";
                return true;
            }

            Bytes reply;
            Result result = client.request(target.request, target.reply,
                { protocol::uds::kTesterPresent, 0x00 }, 500, reply);
            if (result == Result::Ok) {
                std::cout << "Tester present:";
                printReply(reply);
            }
            else {
                std::cout << "No answer to tester present; trying an identifier read...\n";
                reply.clear();
                result = client.request(target.request, target.reply,
                    { protocol::uds::kReadDataByIdentifier, 0xF1, 0x90 }, 500, reply);
                if (result != Result::Ok) {
                    std::cout << "No answer. Check the IDs and that the ignition is on.\n";
                    return true;
                }
            }

            int shown = 0;
            for (unsigned did = 0xF100; did <= 0xF1FF; ++did) {
                if (keyPressed()) {
                    std::cout << "Stopped.\n";
                    return false;
                }
                sleepMs(30);

                reply.clear();
                const Result r = client.request(target.request, target.reply,
                    { protocol::uds::kReadDataByIdentifier, static_cast<uint8_t>(did >> 8), static_cast<uint8_t>(did) },
                    150, reply);

                if (r == Result::Error) {
                    std::cout << "error: " << client.lastError() << "\n";
                    break;
                }
                if (r != Result::Ok)
                    continue;

                if (reply.size() >= 3 && reply[0] == protocol::uds::kNegativeResponse) {
                    const uint8_t code = reply[2];
                    if (code == protocol::uds::kNrcServiceNotSupported ||
                        code == protocol::uds::kNrcServiceNotSupportedInSession) {
                        std::cout << "Service 0x22 not supported here.\n";
                        break;
                    }
                    if (code == protocol::uds::kNrcRequestOutOfRange)
                        continue;                   // identifier not supported: skip
                    printDid(did, reply);           // other refusals are worth seeing
                    ++shown;
                    continue;
                }

                if (reply.size() >= 3 && reply[0] == protocol::uds::kReadDataByIdentifier + protocol::uds::kPositiveResponseOffset) {
                    const uint8_t* data = reply.data() + 3;
                    const size_t size = reply.size() - 3;
                    std::cout << common::hex(did, 4) << "  " << common::toHex(data, size)
                        << " |" << common::toAscii(data, size) << "|\n";
                    ++shown;
                }
            }
            std::cout << shown << " identifier(s) answered.\n";
            return true;
        }

        void cmdIdent(DiagClient& client, const Args& args)
        {
            const char* usage = "Usage: ident <module|id> [replyId]   e.g. ident airbag\n";
            size_t i = 0;
            Target target;
            if (args.empty()) {
                std::cout << usage;
                return;
            }
            if (!parseTarget(args, i, true, target))
                return;
            if (i != args.size()) {
                std::cout << usage;
                return;
            }
            identModule(client, target);
        }

        void cmdProbe(DiagClient& client, const Args& args)
        {
            const char* usage = "Usage: probe <startReq> <endReq>  (within 0x700-0x7F7, at most 128 addresses)\n";
            unsigned first = 0;
            unsigned last = 0;
            if (args.size() != 2 || !common::parseHex(args[0], first) || !common::parseHex(args[1], last) ||
                first < protocol::obd2::kFirstDiagnosticId || last > 0x7F7 || last < first || last - first > 0x7F) {
                std::cout << usage;
                return;
            }
            std::cout << findModules(client, first, last).size() << " module(s) answered.\n";
        }

        // Finds every module in 0x700-0x7F7 that answers at request + 8, then identifies each.
        void cmdSweep(DiagClient& client, const Args&)
        {
            const std::vector<Target> modules = findModules(client, 0x700, 0x7F7);

            std::cout << "\n" << modules.size() << " module(s) answered. Identifying each (any key stops)...\n";
            for (const Target& module : modules)
                if (!identModule(client, module))
                    break;

            std::cout << "\nSweep finished.\n";
        }

        // --- pids ------------------------------------------------------------------------

        // Asks the engine ECU which standard PIDs it supports. The answer comes as 32-bit lists:
        // PID 00 covers 01-20, PID 20 covers 21-40, and so on. The last bit of each list says
        // whether another list follows.
        void cmdPids(DiagClient& client, const Args&)
        {
            std::cout << "Asking the engine ECU which standard PIDs it supports...\n";

            std::vector<unsigned> supported;
            for (unsigned base = 0x00; base <= 0xC0; base += 0x20) {
                std::vector<int> data;
                const Result result = client.queryPid(static_cast<uint8_t>(base), 800, data);
                if (result == Result::Error) {
                    std::cout << "  error: " << client.lastError() << "\n";
                    return;
                }
                if (result == Result::NoReply || data.size() < 4) {
                    std::cout << "  no reply for the PID 0x" << common::hex(base, 2) << " list\n";
                    break;
                }

                for (unsigned byte = 0; byte < 4; ++byte)
                    for (unsigned bit = 0; bit < 8; ++bit)
                        if (data[byte] & (0x80 >> bit))
                            supported.push_back(base + 1 + byte * 8 + bit);

                if ((data[3] & 0x01) == 0)
                    break;                          // no further list
            }

            int shown = 0;
            for (unsigned pid : supported) {
                if (pid % 0x20 == 0)
                    continue;                       // these only point at the next list

                std::string label = "(not in the menu)";
                for (const vehicle::Measurement& m : vehicle::measurements())
                    if (m.did == 0 && m.pid == pid)
                        label = m.label;
                std::cout << "  " << common::hex(pid, 2) << "  " << label << "\n";
                ++shown;
            }
            std::cout << shown << " PID(s) supported.\n";
        }

        // --- modules / reconnect -------------------------------------------------------

        void cmdModules(DiagClient&, const Args&)
        {
            std::cout << "Known modules (use the name, or the request ID, with raw / dids / ident):\n";
            for (const vehicle::ModuleInfo& module : vehicle::modules()) {
                std::string name = module.name;
                if (!module.alias.empty())
                    name += " (" + module.alias + ")";
                std::cout << "  " << std::left << std::setw(16) << name << std::right
                    << common::hex(module.request, 3) << " -> " << common::hex(module.reply, 3)
                    << "   " << module.description << "\n";
            }
        }

        void cmdReconnect(DiagClient& client, const Args&)
        {
            client.recover();
        }

        // --- command table ---------------------------------------------------------------

        struct Command
        {
            const char* name;
            const char* alias;      // optional second name, or nullptr
            const char* usage;
            const char* help;
            void (*run)(DiagClient&, const Args&);
        };

        const std::vector<Command>& commands()
        {
            static const std::vector<Command> table = {
                { "tcm",       nullptr, "tcm",                            "Mode 01 PID 00 to the CVT (quick link test)",                          cmdTcm },
                { "raw",       "rawx",  "raw <module|id> [reply] <bytes>", "send one read-only request, e.g. raw airbag 22 f1 97",                 cmdRaw },
                { "dids",      nullptr, "dids <module|id> <start> <end>",  "scan service 0x22 identifiers on a module",                            cmdDids },
                { "ident",     nullptr, "ident <module|id> [reply]",       "ask a module to identify itself, e.g. ident airbag",                    cmdIdent },
                { "probe",     nullptr, "probe <start> <end>",             "find modules: tester present to each request ID, reply at +8",         cmdProbe },
                { "sweep",     nullptr, "sweep",                           "probe all of 0x700-0x7F7, then ident every module found",              cmdSweep },
                { "pids",      nullptr, "pids",                            "list the standard PIDs the engine ECU supports",                       cmdPids },
                { "modules",   nullptr, "modules",                         "list the known modules and their addresses",                           cmdModules },
                { "reconnect", "reset", "reconnect",                       "reset the cable's CAN channel (then the whole device)",                cmdReconnect },
            };
            return table;
        }
    }

    void printCommandHelp()
    {
        std::cout << "\nDiagnostic commands (read-only services only):\n";
        for (const Command& command : commands())
            std::cout << "  " << std::left << std::setw(36) << command.usage << command.help << "\n";
        std::cout << std::right;
    }

    bool runCommand(protocol::DiagClient& client, const std::vector<std::string>& words)
    {
        if (words.empty())
            return false;

        for (const Command& command : commands()) {
            if (words[0] == command.name || (command.alias != nullptr && words[0] == command.alias)) {
                command.run(client, Args(words.begin() + 1, words.end()));
                return true;
            }
        }
        return false;
    }
}
