cmake_minimum_required(VERSION 3.16)
project(ofx_nanohost CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ofx_nanohost
    src/main.cpp
)

target_include_directories(ofx_nanohost PRIVATE include)

target_link_libraries(ofx_nanohost PRIVATE dl)
