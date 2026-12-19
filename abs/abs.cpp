#include "abs/abs.h"

namespace modules::abs
{
    vehicle::ModuleInfo info()
    {
        return { "vdc", "abs", 0x7B0, 0x7B8, "VDC (wheel speed / ABS)" };
    }
}
