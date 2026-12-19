add_library(module_engine STATIC engine.cpp)
target_link_libraries(module_engine PUBLIC vehicle_types)
