cmake_minimum_required(VERSION 3.20)
project(GaupeNES LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# SDL2 (git submodule)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
add_subdirectory(SDL2 EXCLUDE_FROM_ALL)

file(GLOB_RECURSE NES_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)

add_executable(GaupeNES ${NES_SOURCES})
target_link_libraries(GaupeNES PRIVATE SDL2::SDL2main SDL2::SDL2-static)
