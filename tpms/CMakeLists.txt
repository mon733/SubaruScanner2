add_library(module_tpms STATIC tpms.cpp)
target_link_libraries(module_tpms PUBLIC vehicle_types)
