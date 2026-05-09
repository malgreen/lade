cmake_minimum_required(VERSION 3.20)
project(LADE VERSION "0.2.0")

set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SDL_SHARED OFF)
set(SDL_STATIC ON)

add_subdirectory(vendor/SDL EXCLUDE_FROM_ALL)

add_executable(LADE src/main.cpp)

target_link_libraries(LADE PRIVATE SDL3::SDL3)
