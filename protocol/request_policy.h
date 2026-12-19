#pragma once

#include "transport/transport.h"

#include <cstdint>

namespace protocol
{
    // Decides whether a request may leave the program. Every message goes through a policy
    // (see GuardedTransport), so no code path can send something the policy does not allow.
    class IRequestPolicy
    {
    public:
        virtual ~IRequestPolicy() = default;

        // `service` receives the request's service ID (0 when there is none), for error messages.
        virtual bool allows(const transport::Message& message, uint8_t& service) const = 0;

        virtual const char* name() const = 0;
    };

    // Only requests that cannot change anything on the car, and only to diagnostic addresses
    // (0x700-0x7FF), never to ordinary broadcast IDs:
    //   0x01, 0x03, 0x09  OBD-II reads
    //   0x22              read data by identifier (2-byte identifiers)
    //   0x19              read stored fault codes
    //   0x3E              tester present (keep-alive)
    //   0x10 0x01         default session only
    class ReadOnlyPolicy final : public IRequestPolicy
    {
    public:
        bool allows(const transport::Message& message, uint8_t& service) const override;
        const char* name() const override { return "read-only guard"; }
    };
}
