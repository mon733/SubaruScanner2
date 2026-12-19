// Crosstrek Scanner: the wiring. Picks the transport, puts the read-only guard in front of it,
// and runs the prompt. Everything else lives in the layer directories.

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "common/text.h"
#include "protocol/diag_client.h"
#include "protocol/guarded_transport.h"
#include "protocol/request_policy.h"
#include "transport/j2534/j2534_transport.h"
#include "ui/active_test_commands.h"
#include "ui/menu.h"

#include <iostream>
#include <string>

namespace
{
    protocol::DiagClient* g_client = nullptr;

    // Runs on Ctrl+C, closing the console window, logoff or shutdown, so the cable is
    // closed properly instead of being left half-open.
    BOOL WINAPI onConsoleEvent(DWORD)
    {
        if (g_client != nullptr)
            g_client->close();
        return FALSE;   // continue with the default behaviour (exit)
    }
}

int main()
{
    // transport (J2534)  ->  guard (read-only policy)  ->  diagnostic client  ->  prompt
    transport::J2534Transport adapter;
    protocol::ReadOnlyPolicy policy;
    protocol::GuardedTransport guarded(adapter, policy);
    protocol::DiagClient client(guarded);
    client.setNotifier([](const std::string& text) { std::cout << text << "\n"; });

    std::cout << "Crosstrek Scanner\n";
    std::cout << "-----------------\n";
    std::cout << "Initializing OpenPort...\n";

    if (!client.openDevice()) {
        std::cout << "Initialization failed.\n";
        std::cout << "Status: " << client.lastStatus() << "\n";
        std::cout << "Error: " << client.lastError() << "\n";
        return 1;
    }

    g_client = &client;
    SetConsoleCtrlHandler(onConsoleEvent, TRUE);

    std::cout << "Connected to device.\n";
    std::cout << "Firmware: " << client.firmwareVersion() << "\n";
    std::cout << "Connecting to ISO15765 (CAN, 500 kbit/s)...\n";

    if (!client.openChannel()) {
        std::cout << "Connection failed. Status: " << client.lastStatus()
            << "  " << client.lastError() << "\n";
        client.close();
        return 1;
    }

    if (!client.transmissionFilterOk())
        std::cout << "Warning: could not start TCM filter (cvt temp will not work).\n";

    std::cout << "Ready. Ignition on, then type what you want to measure.\n";
    ui::printMenu();

    std::string line;
    while (true) {
        std::cout << "\nMeasure what? > ";
        if (!std::getline(std::cin, line))
            break;

        const std::string command = common::normalize(line);
        if (command.empty())
            continue;

        if (command == "quit" || command == "exit" || command == "q")
            break;

        if (command == "list" || command == "help" || command == "?") {
            ui::printMenu();
            continue;
        }

        // Active tests get their own guarded transport (see active_tests/README.md), built
        // fresh from `adapter` for each run; the normal `client` above is never widened.
        if (ui::runActiveTestCommand(adapter, common::split(command)))
            continue;

        if (!ui::runLine(client, command))
            std::cout << "Don't know \"" << line << "\". Type \"list\" to see options.\n";
    }

    client.close();
    g_client = nullptr;

    std::cout << "\nDisconnected.\n";
    return 0;
}
