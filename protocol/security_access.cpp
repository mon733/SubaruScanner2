#include "protocol/security_access.h"

#include <array>
#include <cstdint>

namespace protocol
{
    namespace
    {
        // Round keys for the 4-round Feistel cipher extracted from SSM4/CUW.
        constexpr std::array<uint16_t, 4> kEngineRoundKeys = {
            0xA441, 0x2172, 0xA421, 0x4172  // Mask: 00 60 60 00
        };

        // Standard 4-round Feistel byte permutation (2-byte L, 2-byte R).
        // NOTE: Confirm the exact index order (s[0..3]) against a captured
        // 0x27 seed/key pair from your J2534 proxy log before using on the ECU.
        std::array<uint8_t, 4> calc4RoundFeistel(
            const std::array<uint8_t, 4>& seed,
            const std::array<uint16_t, 4>& roundKeys)
        {
            std::array<uint8_t, 4> state = seed;

            for (uint16_t rk : roundKeys)
            {
                const uint8_t k0 = static_cast<uint8_t>((rk >> 8) & 0xFF);
                const uint8_t k1 = static_cast<uint8_t>(rk & 0xFF);

                // Typical 4-byte Feistel swap:
                //   new L = old R
                //   new R = old L ^ F(old R, round_key)
                const uint8_t next0 = state[2];
                const uint8_t next1 = state[3];
                const uint8_t next2 = static_cast<uint8_t>(state[0] ^ k0);
                const uint8_t next3 = static_cast<uint8_t>(state[1] ^ k1);

                state = { next0, next1, next2, next3 };
            }

            return state;
        }
    }

    common::Bytes computeEngineKey(const common::Bytes& seed)
    {
        if (seed.size() != 4)
            return {};

        const std::array<uint8_t, 4> in = { seed[0], seed[1], seed[2], seed[3] };
        const std::array<uint8_t, 4> out = calc4RoundFeistel(in, kEngineRoundKeys);
        return { out[0], out[1], out[2], out[3] };
    }
}
