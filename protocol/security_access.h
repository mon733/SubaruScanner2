#pragma once

#include "common/bytes.h"

namespace protocol
{
    // Computes the 4-byte engine ECU security access key (UDS 0x27)
    // from a 4-byte ECU seed using the 4-round Feistel constants.
    // Returns an empty buffer if seed.size() != 4.
    common::Bytes computeEngineKey(const common::Bytes& seed);
}
