# active_tests

Reserved for future bidirectional tests (actuator tests, routines, writes). **Nothing is
implemented**: `active_test.h` is only the contract.

The program is read-only on purpose: `protocol/ReadOnlyPolicy` is the single gate in front of the
transport, and it refuses every service that could change something. An active test must not
loosen that gate for everything else, so each test:

1. supplies its own `IRequestPolicy` allowing exactly its (module, service, parameters);
2. runs on a separate `GuardedTransport` + `DiagClient` built from that policy;
3. shows its preconditions and is confirmed by the user before it runs.

To add one later: write the class here, give it a command in `ui/`, and leave `ReadOnlyPolicy`
and the normal client alone. Definitions for the actual requests have to come from a verified
source for this car; none are guessed in this repository.
