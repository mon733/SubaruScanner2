add_library(common STATIC bytes.cpp text.cpp)
target_include_directories(common PUBLIC ${PROJECT_SOURCE_DIR})
