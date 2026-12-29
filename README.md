Work in progress... OBD-2 PIDs implemented. Working on bidirectional tests. Authentication is tricky 

Car: 2017 Crosstrek with TR580 CVT

# SubaruScanner

Read-only diagnostics for a 2017 Crosstrek through a J2534 cable.

## Layers

Each layer only uses the ones above it in this list.

| Directory | Layer | What it holds |
|---|---|---|
| `common/` | helpers | hex/ASCII formatting, hex parsing, command-line text helpers |
| `transport/` | **transport** | `transport.h`: the `ITransport` interface (ISO-TP messages, reply filters). `j2534/`: the J2534 DLL wrapper and its `ITransport`. `can/`: reserved for SocketCAN / custom USB-CAN adapters |
| `protocol/` | **diagnostic protocol** | `ReadOnlyPolicy` (what may be sent), `GuardedTransport` (enforces a policy on any transport), `DiagClient` (requests, PID/DID reads, cable recovery), OBD-II/UDS constants |
| `vehicle/` | **vehicle modules** | `types.h`, and `registry` that gathers everything the program knows about the car |
| `engine/` `transmission/` `abs/` `srs/` `tpms/` | module folders | one folder per module: its address and, where there are any, its measurements |
| `ui/` | **user interface** | menu, commands (`raw`, `dids`, `ident`, `probe`, `sweep`, ...), measurement streaming, keyboard input |
| `app/` | wiring | `main.cpp`: transport -> guard -> client -> prompt |
| `active_tests/` | first real test | `fan_test`: a captured, narrowly-whitelisted UDS routine (0x7E0: 31 01/02/03 40 03), run through `test fan` |
| `tests/` | tests | no-hardware tests using `fake_transport.h` |

```
J2534Transport  ->  GuardedTransport(ReadOnlyPolicy)  ->  DiagClient  ->  ui commands
 (any ITransport)     the only gate for outgoing messages
```

## Build (Windows, 32-bit: the J2534 DLL is 32-bit)

    cmake -S . -B build -A Win32
    cmake --build build --config Release

A 64-bit configure prints a warning. On Linux only the libraries and tests build, because no
transport for it exists yet (`ctest` in the build folder runs the tests).

## Adding things

* **A measurement**: add one line to the module's `measurements()` (`obdPid(...)` for a standard
  mode 01 PID, `moduleDid(...)` for a service 0x22 identifier). It shows up in the menu by itself.
* **A module**: add a folder like `srs/` (or a line in `vehicle/registry.cpp` for modules that are
  only named). It becomes usable as `ident <name>`, `raw <name> ...`, `dids <name> ...`.
* **Another adapter**: implement `transport::ITransport` (see `transport/can/README.md`) and pick it
  in `app/main.cpp`. The guard, client and UI do not change.
* **Active tests**: read `active_tests/README.md` first. The read-only policy must stay as it is.

## Behaviour that is intentionally the same as before

CAN IDs, request payloads, timeouts (150/400/500/800 ms), the 0x78 "response pending" wait, the
TX-echo handling, `queryPid` accepting replies only from 0x7E8, the read-only whitelist (0x01, 0x03,
0x09, 0x22, 0x19, 0x3E, 0x10 01, addresses 0x700-0x7FF only), and the recovery order (reopen the
channel, then the whole device, probing the engine after each).

## What changed

* `sniff`, `sniffcmp`, `watch` are gone (agreed earlier; the seat project is finished). Raw frame
  capture would need a raw-CAN capability in `ITransport`, which was left out on purpose.
* Fuel-trim aliases fixed: bank 1 answered to `... fuel trim 2` by mistake (copy-paste), so
  `long term fuel trim 2` returned bank 1.
* Commands accept module names (`ident airbag`, `raw cvt 22 10 d2`, `dids airbag f100 f1ff`);
  hex IDs and the old `rawx 753 75b ...` form still work. New command: `modules`.
* `raw` now works for any module (it was `rawx`); the engine and CVT still reset a stuck cable and
  retry, other modules only report.
* The "could not re-open" message says "adapter" instead of "J2534".
* More standard OBD-II values (ambient temperature, control module voltage, run time, pedal and
  throttle positions, MIL and cleared-code counters), taken from the SAE J1979 entries Pelican
  lists for every model year, and a `pids` command that shows which ones the ECU really supports.


## The first active test: fan

`test fan` runs the one real bidirectional test in this program: the engine ECU's radiator
fan test. Its command sequence was captured verbatim from the "Fan" entry in a licensed
Subaru Select Monitor session, via the logging J2534 proxy in `j2534_proxy/` (a separate
tool, not part of this build) -- nothing here is guessed. It asks the engine ECU (0x7E0) to
run UDS routine 0x4003 (`31 01 40 03`), polls its status (`31 03 40 03`), and sends the stop
(`31 02 40 03`) either after ~2 seconds or as soon as the module itself reports stopped.

It runs on its own `GuardedTransport`, built from `FanTestPolicy` -- a policy that allows
only those three exact byte sequences to 0x7E0, nothing else. The program's normal
`ReadOnlyPolicy` is untouched; this test cannot be used to send anything beyond what was
captured. The command always shows its preconditions and asks for a typed "yes" before it
sends anything.

To add another captured test: follow the same shape in `active_tests/fan_test.*` (its own
policy allowing only the captured bytes, its own `IActiveTest`), add a case to
`ui/active_test_commands.cpp`, and document exactly what was captured and from where, the
same way this one does.
