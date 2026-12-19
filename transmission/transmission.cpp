#include "transmission/transmission.h"

namespace modules::transmission
{
    namespace
    {
        // Confirmed on the car: value - 50 (degrees C).
        double cvtTempC(const std::vector<int>& d) { return d[0] - 50.0; }
    }

    vehicle::ModuleInfo info()
    {
        return { "cvt", "", 0x7E1, 0x7E9, "CVT" };
    }

    std::vector<vehicle::Measurement> measurements()
    {
        return {
            vehicle::moduleDid("CVT fluid temperature", { "cvt temp", "cvt fluid", "cvt" }, "cvt", 0x10D2, 1, "C", cvtTempC),
        };
    }
}
