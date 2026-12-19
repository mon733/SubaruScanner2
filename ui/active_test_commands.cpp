#include "ui/active_test_commands.h"

#include "active_tests/fan_test.h"
#include "protocol/diag_client.h"
#include "protocol/guarded_transport.h"

#include <iostream>
#include <string>

namespace ui
{
    namespace
    {
        // Every active test runs here: a fresh GuardedTransport built from that one test's own
        // policy, over the same underlying transport. SubaruScanner's normal ReadOnlyPolicy and
        // DiagClient are never touched, so an active test can never widen what the rest of the
        // program is allowed to send.
        void runFanTest(transport::ITransport& rawTransport)
        {
            active_tests::FanTest test;
            const active_tests::ActiveTestInfo info = test.info();

            std::cout << "\n== " << info.name << " ==\n" << info.description << "\n\n";
            std::cout << "Preconditions:\n" << test.preconditions() << "\n\n";
            std::cout << "This will run the real radiator fan briefly. Type \"yes\" to proceed, anything else to cancel.\n";
            std::cout << "> ";

            std::string answer;
            if (!std::getline(std::cin, answer) || answer != "yes") {
                std::cout << "Cancelled.\n";
                return;
            }

            protocol::GuardedTransport guarded(rawTransport, test.policy());
            protocol::DiagClient client(guarded);
            client.setNotifier([](const std::string& text) { std::cout << text << "\n"; });

            // The main program's own channel/filters are already open on rawTransport; this
            // reuses them (no second openChannel) since GuardedTransport only adds a policy
            // check in front of the same underlying connection.
            const bool ok = test.run(client);
            std::cout << (ok ? "Test finished.\n" : "Test did not complete cleanly -- see messages above.\n");
        }
    }

    void printActiveTestHelp()
    {
        std::cout << "\nActive tests (each asks for confirmation; everything else stays read-only):\n";
        std::cout << "  test fan                    run the captured fan test routine (0x7E0, ~2s)\n";
    }

    bool runActiveTestCommand(transport::ITransport& rawTransport, const std::vector<std::string>& words)
    {
        if (words.empty() || words[0] != "test")
            return false;

        std::string rest;
        for (size_t i = 1; i < words.size(); ++i) {
            if (i > 1) rest += ' ';
            rest += words[i];
        }

        if (rest == "fan") {
            runFanTest(rawTransport);
            return true;
        }

        std::cout << "Unknown test \"" << rest << "\". Type \"list\" to see available tests.\n";
        return true;
    }
}
