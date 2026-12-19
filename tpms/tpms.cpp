#include "tpms/tpms.h"

namespace modules::tpms
{
    vehicle::ModuleInfo info()
    {
        return { "tpms", "", 0x753, 0x75B, "Tire pressure (address from a reference; it did not answer the sweep)" };
    }
}
