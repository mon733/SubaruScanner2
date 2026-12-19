#pragma once

#include "vehicle/types.h"

#include <string>
#include <vector>

namespace vehicle
{
    // All known modules and measurements, in menu order.
    const std::vector<ModuleInfo>& modules();
    const std::vector<Measurement>& measurements();

    // Lookups take an already-normalised (lower-case) name; nullptr if unknown.
    const ModuleInfo* findModule(const std::string& name);
    const Measurement* findMeasurement(const std::string& name);
}
