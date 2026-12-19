add_library(transport_j2534 STATIC j2534_api.cpp j2534_transport.cpp)
target_link_libraries(transport_j2534 PUBLIC transport advapi32)
