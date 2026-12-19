add_library(module_srs STATIC srs.cpp)
target_link_libraries(module_srs PUBLIC vehicle_types)
