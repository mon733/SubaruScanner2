#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace vehicle
{
    // One control unit on the car, reached with a request CAN ID and answering on a reply CAN ID.
    struct ModuleInfo
    {
        std::string name;           // what you type: "airbag"
        std::string alias;          // optional second name: "srs" (empty = none)
        uint32_t request;
        uint32_t reply;
        std::string description;
    };

    using Converter = double (*)(const std::vector<int>& data);

    // A value the program can stream. Either a standard OBD-II mode 01 PID asked of the engine
    // ECU (did == 0), or a service 0x22 identifier asked of one module (did != 0).
    struct Measurement
    {
        std::string label;                  // shown while streaming
        std::vector<std::string> names;     // everything you can type for it
        uint8_t pid;                        // mode 01 PID (unused when did != 0)
        size_t minBytes;                    // data bytes the conversion needs
        std::string unit;
        Converter convert;
        unsigned did = 0;                   // 0 = mode 01 PID
        std::string module;                 // module name for did reads
    };

    // A standard OBD-II mode 01 value from the engine ECU.
    inline Measurement obdPid(std::string label, std::vector<std::string> names, uint8_t pid,
        size_t minBytes, std::string unit, Converter convert)
    {
        return Measurement{ std::move(label), std::move(names), pid, minBytes, std::move(unit), convert, 0, "" };
    }

    // A service 0x22 identifier read from one module.
    inline Measurement moduleDid(std::string label, std::vector<std::string> names, std::string module,
        unsigned did, size_t minBytes, std::string unit, Converter convert)
    {
        return Measurement{ std::move(label), std::move(names), 0, minBytes, std::move(unit), convert, did,
            std::move(module) };
    }
}
