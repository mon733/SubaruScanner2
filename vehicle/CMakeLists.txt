# Plain data types shared by the module folders (engine/, transmission/, ...).
add_library(vehicle_types INTERFACE)
target_include_directories(vehicle_types INTERFACE ${PROJECT_SOURCE_DIR})

# Everything the program knows about this car, collected from the module folders.
add_library(vehicle_registry STATIC registry.cpp)
target_link_libraries(vehicle_registry PUBLIC vehicle_types
  module_engine module_transmission module_abs module_srs module_tpms)
