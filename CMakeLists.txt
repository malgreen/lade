# === CMAKE SETUP ===
cmake_minimum_required(VERSION 3.24)
include(FetchContent)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


# === PROJECT SETUP ===
project(LADE VERSION "0.1.0")
add_executable(LADE 
    src/main.cpp
    src/gui.cpp
    src/core.cpp
)


# === SDL SETUP ===
set(SDL_VERSION 3.4.8)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
FetchContent_Declare(
    sdl
    URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-${SDL_VERSION}.tar.gz
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(sdl)
include_directories(${sdl_SOURCE_DIR}/include)
target_link_libraries(LADE PRIVATE SDL3::SDL3)


# === IMGUI SETUP ===
set(IMGUI_VERSION 1.92.8)
FetchContent_Declare(
    imgui
    URL https://github.com/ocornut/imgui/archive/refs/tags/v${IMGUI_VERSION}-docking.tar.gz
)
FetchContent_MakeAvailable(imgui)
add_library(IMGUI STATIC 
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlgpu3.cpp
)
include_directories(${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(LADE PRIVATE IMGUI)


# === FONTS === 
set(ARIMO_FONT_VERSION 3.4.0)
FetchContent_Declare(
    arimo
    URL https://github.com/ryanoasis/nerd-fonts/releases/download/v${ARIMO_FONT_VERSION}/Arimo.zip
)
FetchContent_MakeAvailable(arimo)
add_custom_target(ARIMO ALL
    COMMAND ${CMAKE_COMMAND} -E copy 
    ${arimo_SOURCE_DIR}/ArimoNerdFont-Regular.ttf
    ${PROJECT_BINARY_DIR}
    COMMENT "Copying ArimoNerdFont to build..."
)
add_dependencies(LADE ARIMO)

