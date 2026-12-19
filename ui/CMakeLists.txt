add_library(ui STATIC keyboard.cpp measure.cpp diag_commands.cpp active_test_commands.cpp menu.cpp)
target_include_directories(ui PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(ui PUBLIC protocol vehicle_registry active_tests common)
