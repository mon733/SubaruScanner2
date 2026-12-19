# Unit tests: no hardware needed. Everything above the transport interface runs against
# tests/fake_transport.h.
function(add_unit_test name)
  add_executable(${name} ${ARGN})
  target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  add_test(NAME ${name} COMMAND ${name})
endfunction()

add_unit_test(test_common test_common.cpp)
target_link_libraries(test_common PRIVATE common)

add_unit_test(test_transport test_transport.cpp)
target_link_libraries(test_transport PRIVATE transport)
