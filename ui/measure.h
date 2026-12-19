#pragma once

#include "protocol/diag_client.h"
#include "vehicle/types.h"

namespace ui
{
    // The "Available measurements" part of the menu.
    void printMeasurementList();

    // Reads one measurement every 500 ms until a key is pressed. If nothing answers three
    // times in a row it resets the cable once (same behaviour as the original program).
    void stream(protocol::DiagClient& client, const vehicle::Measurement& measurement);
}
