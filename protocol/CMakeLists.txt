add_library(protocol STATIC
  request_policy.cpp
  guarded_transport.cpp
  diag_client.cpp
  security_access.cpp)
target_include_directories(protocol PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(protocol PUBLIC transport common)
