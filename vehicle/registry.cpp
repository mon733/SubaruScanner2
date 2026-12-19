#include "vehicle/registry.h"

#include "abs/abs.h"
#include "engine/engine.h"
#include "srs/srs.h"
#include "tpms/tpms.h"
#include "transmission/transmission.h"

namespace vehicle
{
    namespace
    {
        // Modules that identified themselves through the diagnostic sweep (their own names for
        // themselves, from identifier F197) but that nothing in this program talks to yet.
        std::vector<ModuleInfo> discoveredModules()
        {
            return {
                { "meter",   "", 0x783, 0x78B, "METER (combination meter)" },
                { "keyless", "", 0x751, 0x759, "Keyless Access System" },
                { "integ",   "", 0x752, 0x75A, "Integ. Unit (also answered at 0x767 and 0x7D6)" },
                { "dcm",     "", 0x776, 0x77E, "Data Communication Module" },
                { "ac",      "", 0x7C4, 0x7CC, "Air Condition System" },
                { "radar-l", "", 0x742, 0x74A, "Radar assy B&S LH" },
                { "radar-r", "", 0x743, 0x74B, "Radar assy B&S RH" },
            };
        }

        std::vector<ModuleInfo> buildModules()
        {
            std::vector<ModuleInfo> all = {
                modules::engine::info(),
                modules::transmission::info(),
                modules::abs::info(),
                modules::srs::info(),
                modules::tpms::info(),
            };
            for (const ModuleInfo& module : discoveredModules())
                all.push_back(module);
            return all;
        }

        std::vector<Measurement> buildMeasurements()
        {
            std::vector<Measurement> all = modules::engine::measurements();
            for (const Measurement& m : modules::transmission::measurements())
                all.push_back(m);
            return all;
        }
    }

    const std::vector<ModuleInfo>& modules()
    {
        static const std::vector<ModuleInfo> all = buildModules();
        return all;
    }

    const std::vector<Measurement>& measurements()
    {
        static const std::vector<Measurement> all = buildMeasurements();
        return all;
    }

    const ModuleInfo* findModule(const std::string& name)
    {
        for (const ModuleInfo& module : modules())
            if (module.name == name || (!module.alias.empty() && module.alias == name))
                return &module;
        return nullptr;
    }

    const Measurement* findMeasurement(const std::string& name)
    {
        for (const Measurement& measurement : measurements())
            for (const std::string& candidate : measurement.names)
                if (candidate == name)
                    return &measurement;
        return nullptr;
    }
}
