#pragma once

#include "protocol/diag_client.h"
#include "transport/transport.h"

#include <string>
#include <vector>

namespace ui
{
    void printActiveTestHelp();

    // Runs a normalised "test ..." line. Returns false if the first word isn't "test".
    // `rawTransport` is the unguarded transport underneath the program's own GuardedTransport
    // (see active_tests/active_test.h for why an active test needs its own guard instead of
    // reusing the read-only one).
    bool runActiveTestCommand(transport::ITransport& rawTransport, const std::vector<std::string>& words);
}
