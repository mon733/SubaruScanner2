#pragma once

#include "protocol/diag_client.h"

#include <string>

namespace ui
{
    // Measurements first, then the diagnostic commands.
    void printMenu();

    // Runs a normalised line (lower case, single spaces) as a measurement or a command.
    // Returns false if it is neither.
    bool runLine(protocol::DiagClient& client, const std::string& line);
}
