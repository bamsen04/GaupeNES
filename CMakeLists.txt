cmake_minimum_required(VERSION 3.20)
project(GaupeNES LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE NES_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)

add_executable(GaupeNES ${NES_SOURCES})
