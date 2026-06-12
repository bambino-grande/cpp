cmake_minimum_required(VERSION 3.10)

project(LABWORK5 VERSION 1.0 DESCRIPTION "C++ Labwork 5 Project" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_subdirectory(lib)
add_subdirectory(bin)