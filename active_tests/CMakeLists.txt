# The contract (active_test.h) is header-only. fan_test is the first real
# implementation: a single, narrowly-scoped test captured from a licensed Select Monitor
# session via the logging J2534 proxy (see README.md). Its own IRequestPolicy allows only
# the three exact byte sequences that test needs; the default ReadOnlyPolicy used by the
# rest of the program is untouched.
add_library(active_tests STATIC fan_test.cpp)
target_include_directories(active_tests PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(active_tests PUBLIC protocol)
