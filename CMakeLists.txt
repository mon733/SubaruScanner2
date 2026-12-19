cmake_minimum_required(VERSION 3.16)
project(SubaruScanner LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra)
endif()

# The OpenPort's J2534 DLL (op20pt32.dll) is 32-bit, so a 64-bit build cannot load it.
# Configure with:  cmake -S . -B build -A Win32
if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(WARNING "64-bit build: 32-bit J2534 DLLs (such as the OpenPort's) cannot be loaded. "
                  "Re-configure with -A Win32 (Visual Studio) or a 32-bit toolchain.")
endif()

# Layers, bottom to top: common -> transport -> protocol -> vehicle (+ module folders) -> ui -> app
add_subdirectory(common)
add_subdirectory(transport)
add_subdirectory(protocol)
add_subdirectory(vehicle)
add_subdirectory(engine)
add_subdirectory(transmission)
add_subdirectory(abs)
add_subdirectory(srs)
add_subdirectory(tpms)
add_subdirectory(active_tests)
add_subdirectory(ui)
add_subdirectory(app)

enable_testing()
add_subdirectory(tests)
