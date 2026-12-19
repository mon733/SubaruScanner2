# The program itself. It needs a transport that can reach the car; today that is J2534 (Windows).
# A SocketCAN or custom-adapter transport (see transport/can/README.md) would add its own branch.
if(WIN32)
  add_executable(SubaruScanner main.cpp)
  target_link_libraries(SubaruScanner PRIVATE transport_j2534 protocol ui vehicle_registry common)
else()
  message(STATUS "No hardware transport for this platform yet: only the libraries and unit tests are built.")
endif()
