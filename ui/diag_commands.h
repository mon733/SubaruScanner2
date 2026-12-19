#pragma once

#include "protocol/diag_client.h"

#include <string>
#include <vector>

namespace ui
{
    // The "Diagnostic commands" part of the menu.
    void printCommandHelp();

    // Runs one command. `words` is a normalised line split into words ("raw", "airbag", "22" ...).
    // Returns false if the first word is not a command.
    bool runCommand(protocol::DiagClient& client, const std::vector<std::string>& words);
}
