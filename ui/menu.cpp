#include "ui/menu.h"

#include "common/text.h"
#include "ui/active_test_commands.h"
#include "ui/diag_commands.h"
#include "ui/measure.h"
#include "vehicle/registry.h"

#include <iostream>

namespace ui
{
    void printMenu()
    {
        printMeasurementList();
        printCommandHelp();
        printActiveTestHelp();
        std::cout << "\nOther commands: \"list\" (this menu), \"quit\"\n";
    }

    bool runLine(protocol::DiagClient& client, const std::string& line)
    {
        if (const vehicle::Measurement* measurement = vehicle::findMeasurement(line)) {
            stream(client, *measurement);
            return true;
        }
        return runCommand(client, common::split(line));
    }
}
