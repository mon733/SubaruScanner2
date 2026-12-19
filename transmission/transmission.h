#pragma once

#include "vehicle/types.h"

namespace modules::transmission
{
    vehicle::ModuleInfo info();

    // Values read with service 0x22 from the CVT computer.
    std::vector<vehicle::Measurement> measurements();
}
