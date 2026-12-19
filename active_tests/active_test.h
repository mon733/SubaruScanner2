#pragma once

#include "protocol/diag_client.h"
#include "protocol/request_policy.h"

#include <string>

// DESIGN ONLY. No active test exists, nothing registers or runs one, and no command invokes this.
//
// An "active test" is anything that makes the car do something (actuator tests, routines,
// writes), as opposed to the reads the program does today. This header fixes the shape such a
// test must take so that adding one later cannot weaken the read-only guarantees:
//
//  * Every test carries its OWN request policy that allows exactly the services, module and
//    parameters that test needs, nothing more. The default ReadOnlyPolicy stays untouched and
//    keeps blocking all of it.
//  * A test never runs on the normal DiagClient. A runner builds a separate
//    GuardedTransport(adapter, test.policy()) and DiagClient for the duration of that one test,
//    so the read-only paths can never gain write access.
//  * The user must be shown preconditions() and confirm before run() is called.
//
// See active_tests/README.md.
namespace active_tests
{
    struct ActiveTestInfo
    {
        std::string name;           // what the user types
        std::string module;         // module the test acts on (vehicle::ModuleInfo::name)
        std::string description;
    };

    class IActiveTest
    {
    public:
        virtual ~IActiveTest() = default;

        virtual ActiveTestInfo info() const = 0;

        // The only requests this test may send.
        virtual const protocol::IRequestPolicy& policy() const = 0;

        // What must be true before it runs (parked, engine off, ...), shown for confirmation.
        virtual std::string preconditions() const = 0;

        // Runs the test on a client whose transport is guarded by policy().
        virtual bool run(protocol::DiagClient& client) = 0;
    };
}
