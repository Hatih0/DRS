cmake_minimum_required(VERSION 3.10)
project(DRS_Backend_Linux)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Trouver jsoncpp (optionnel pour Linux)
find_package(jsoncpp CONFIG QUIET)

# Headers
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Sources
set(SOURCES
    src/DRSServer.cpp
    src/DRSLoadBalancer.cpp
    src/main.cpp
)

# Exécutable
add_executable(drs_server ${SOURCES})

# Lier les bibliothèques Unix
target_link_libraries(drs_server PRIVATE pthread)

# Lier jsoncpp si disponible
if(jsoncpp_FOUND)
    target_link_libraries(drs_server PRIVATE jsoncpp)
endif()

# Test executable pour le load balancer
add_executable(test_load_balancer src/test_load_balancer.cpp src/DRSLoadBalancer.cpp)
target_link_libraries(test_load_balancer PRIVATE pthread)

