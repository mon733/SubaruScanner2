#pragma once

// A deliberately tiny test harness: CHECK / CHECK_EQ count failures, TEST_RESULT() is the exit code.

#include <iostream>
#include <sstream>
#include <string>

namespace testfw
{
    struct State { int checks = 0; int failures = 0; };
    inline State& state() { static State s; return s; }

    template<typename A, typename B>
    inline void checkEqual(const A& a, const B& b, const char* ea, const char* eb, const char* file, int line)
    {
        ++state().checks;
        if (!(a == b)) {
            ++state().failures;
            std::ostringstream msg;
            msg << file << ":" << line << ": CHECK_EQ failed: " << ea << " == " << eb
                << "\n    left:  " << a << "\n    right: " << b << "\n";
            std::cerr << msg.str();
        }
    }
}

#define CHECK(cond) \
    do { ++testfw::state().checks; \
         if (!(cond)) { ++testfw::state().failures; \
             std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #cond "\n"; } } while (0)

#define CHECK_EQ(a, b) testfw::checkEqual((a), (b), #a, #b, __FILE__, __LINE__)

#define TEST_RESULT() \
    (std::cout << testfw::state().checks << " checks, " << testfw::state().failures << " failed\n", \
     testfw::state().failures == 0 ? 0 : 1)
