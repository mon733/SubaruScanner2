#include "srs/srs.h"

namespace modules::srs
{
    vehicle::ModuleInfo info()
    {
        return { "airbag", "srs", 0x780, 0x788, "Airbag System" };
    }
}
