#include "common/text.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace common
{
    std::string normalize(std::string line)
    {
        std::transform(line.begin(), line.end(), line.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        const char* whitespace = " \t\r\n";
        const size_t first = line.find_first_not_of(whitespace);
        if (first == std::string::npos)
            return "";
        const size_t last = line.find_last_not_of(whitespace);
        line = line.substr(first, last - first + 1);

        std::string out;
        bool lastWasSpace = false;
        for (char c : line) {
            if (c == ' ' || c == '\t') {
                if (!lastWasSpace)
                    out += ' ';
                lastWasSpace = true;
            }
            else {
                out += c;
                lastWasSpace = false;
            }
        }
        return out;
    }

    std::vector<std::string> split(const std::string& line)
    {
        std::vector<std::string> words;
        std::istringstream in(line);
        std::string word;
        while (in >> word)
            words.push_back(word);
        return words;
    }
}
