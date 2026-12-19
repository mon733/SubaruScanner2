add_library(transport INTERFACE)
target_include_directories(transport INTERFACE ${PROJECT_SOURCE_DIR})
target_link_libraries(transport INTERFACE common)

if(WIN32)
  add_subdirectory(j2534)
endif()
