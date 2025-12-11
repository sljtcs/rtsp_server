cmake_minimum_required(VERSION 3.15)
project(quick_test VERSION 1.0)
set(CMAKE_CXX_STANDARD 20)

set(project_dir ${CMAKE_CURRENT_SOURCE_DIR})

include(${CMAKE_SOURCE_DIR}/arch/cmake/3rd.cmake)

add_subdirectory(util)
add_subdirectory(src)
add_subdirectory(test)
