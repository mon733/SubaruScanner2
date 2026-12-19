#pragma once

#include <string>
#include <vector>

namespace common
{
    // Lower-cases, trims and collapses runs of spaces/tabs into one space.
    std::string normalize(std::string line);

    // Splits on single spaces (use after normalize()).
    std::vector<std::string> split(const std::string& line);
}
