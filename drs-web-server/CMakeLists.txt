cmake_minimum_required(VERSION 3.10)
project(DRS_WebServer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Headers
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Sources
set(SOURCES
    src/DRSWebServer.cpp
    src/main.cpp
)

# Exécutable
add_executable(drs_webserver ${SOURCES})

# Lier les bibliothèques Unix
target_link_libraries(drs_webserver PRIVATE pthread)
