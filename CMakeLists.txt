# === CMAKE SETUP ===
cmake_minimum_required(VERSION 3.24)
include(FetchContent)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


# === PROJECT SETUP ===
project(LADE VERSION "0.1.0")
add_executable(LADE src/main.cpp)


# === SDL SETUP ===
set(SDL_VERSION 3.4.8)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
FetchContent_Declare(
    sdl
    URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-${SDL_VERSION}.tar.gz
)
FetchContent_MakeAvailable(sdl)
target_link_libraries(LADE PRIVATE SDL3::SDL3)
target_include_directories(LADE PRIVATE ${sdl_SOURCE_DIR}/include) # sdl_SOURCE_DIR is defined by FetchContent_MakeAvailable
