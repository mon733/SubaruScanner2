#pragma once

#include "vehicle/types.h"

namespace modules::engine
{
    vehicle::ModuleInfo info();

    // Standard OBD-II mode 01 values read from the engine ECU.
    std::vector<vehicle::Measurement> measurements();
}
