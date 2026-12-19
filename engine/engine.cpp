#include "engine/engine.h"

namespace modules::engine
{
    using vehicle::obdPid;

    namespace
    {
        // Conversions from SAE J1979. A = first data byte, B = second.
        double rpm(const std::vector<int>& d) { return (d[0] * 256.0 + d[1]) / 4.0; }
        double coolantC(const std::vector<int>& d) { return d[0] - 40.0; }
        double speedKph(const std::vector<int>& d) { return d[0]; }
        double mafGs(const std::vector<int>& d) { return (d[0] * 256.0 + d[1]) / 100.0; }
        double percent(const std::vector<int>& d) { return d[0] * 100.0 / 255.0; }
        double intakeC(const std::vector<int>& d) { return d[0] - 40.0; }
        double mapKpa(const std::vector<int>& d) { return d[0]; }
        double timingDeg(const std::vector<int>& d) { return d[0] / 2.0 - 64.0; }
        double fuelTrim(const std::vector<int>& d) { return d[0] * (100.0 / 128.0) - 100.0; }
        double ambientC(const std::vector<int>& d) { return d[0] - 40.0; }
        double volts(const std::vector<int>& d) { return (d[0] * 256.0 + d[1]) / 1000.0; }
        double word(const std::vector<int>& d) { return d[0] * 256.0 + d[1]; }
        double count(const std::vector<int>& d) { return d[0]; }
    }

    vehicle::ModuleInfo info()
    {
        return { "engine", "ecu", 0x7E0, 0x7E8, "Engine (2.0 DOHC)" };
    }

    std::vector<vehicle::Measurement> measurements()
    {
        return {
            obdPid("Engine RPM",                  { "rpm", "engine rpm" },                          0x0C, 2, "rpm",  rpm),
            obdPid("Coolant temperature",         { "coolant temp", "coolant", "temp", "ect" },     0x05, 1, "C",    coolantC),
            obdPid("Vehicle speed",               { "speed", "vehicle speed" },                     0x0D, 1, "km/h", speedKph),
            obdPid("Mass air flow",               { "maf", "air flow", "mass air flow" },           0x10, 2, "g/s",  mafGs),
            obdPid("Throttle position",           { "throttle", "throttle position" },              0x11, 1, "%",    percent),
            obdPid("Engine load",                 { "load", "engine load" },                        0x04, 1, "%",    percent),
            obdPid("Intake air temp",             { "intake temp", "intake air temp", "iat" },      0x0F, 1, "C",    intakeC),
            obdPid("Intake manifold pressure",    { "map", "manifold pressure" },                   0x0B, 1, "kPa",  mapKpa),
            obdPid("Timing advance",              { "timing", "timing advance" },                   0x0E, 1, "deg",  timingDeg),
            obdPid("Long Term Fuel Trim Bank 1",  { "ltft1", "long term fuel 1", "long term fuel trim 1" },    0x07, 1, "%", fuelTrim),
            obdPid("Short Term Fuel Trim Bank 1", { "stft1", "short term fuel 1", "short term fuel trim 1" }, 0x06, 1, "%", fuelTrim),
            obdPid("Long Term Fuel Trim Bank 2",  { "ltft2", "long term fuel 2", "long term fuel trim 2" },    0x09, 1, "%", fuelTrim),
            obdPid("Short Term Fuel Trim Bank 2", { "stft2", "short term fuel 2", "short term fuel trim 2" }, 0x08, 1, "%", fuelTrim),

            // More standard SAE J1979 values. Whether this ECU supports each one is what the
            // "pids" command shows.
            obdPid("Ambient air temperature",      { "ambient", "ambient temp", "ambient air temp", "aat" },    0x46, 1, "C",     ambientC),
            obdPid("Control module voltage",       { "voltage", "battery voltage", "control module voltage" },  0x42, 2, "V",     volts),
            obdPid("Time since engine start",      { "runtime", "run time", "time since start" },               0x1F, 2, "s",     word),
            obdPid("Throttle position B",          { "throttle b", "throttle position b" },                     0x47, 1, "%",     percent),
            obdPid("Relative throttle position",   { "relative throttle", "throttle relative" },                0x45, 1, "%",     percent),
            obdPid("Accelerator pedal D",          { "pedal d", "accelerator pedal d" },                        0x49, 1, "%",     percent),
            obdPid("Accelerator pedal E",          { "pedal e", "accelerator pedal e" },                        0x4A, 1, "%",     percent),
            obdPid("Relative accelerator pedal",   { "relative pedal", "pedal relative" },                      0x5A, 1, "%",     percent),
            obdPid("Distance with MIL on",         { "mil distance" },                                          0x21, 2, "km",    word),
            obdPid("Run time with MIL on",         { "mil time" },                                              0x4D, 2, "min",   word),
            obdPid("Distance since codes cleared", { "distance since clear", "clear distance" },                0x31, 2, "km",    word),
            obdPid("Run time since codes cleared", { "time since clear", "clear time" },                        0x4E, 2, "min",   word),
            obdPid("Warm-ups since codes cleared", { "warm-ups", "warmups" },                                   0x30, 1, "count", count),
        };
    }
}
