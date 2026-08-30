# === CMAKE SETUP ===
cmake_minimum_required(VERSION 3.24)
include(FetchContent)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_BUILD_PARALLEL_LEVEL 8)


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
add_compile_definitions(IMGUI_ENABLE_FREETYPE)
add_library(IMGUI STATIC 
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlgpu3.cpp
    ${imgui_SOURCE_DIR}/misc/freetype/imgui_freetype.cpp
)
include_directories(${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends ${imgui_SOURCE_DIR}/misc/freetype)
target_link_libraries(LADE PRIVATE IMGUI)


# === IMGUICOLORTEXTEDIT SETUP ===
set(IMGUICOLORTEXTEDIT_TAG ca2f9f1462e3b60e56351bc466acda448c5ea50d)
FetchContent_Declare(
    imguicolortextedit
    GIT_REPOSITORY https://github.com/BalazsJako/ImGuiColorTextEdit.git
    GIT_TAG ${IMGUICOLORTEXTEDIT_TAG}
)
FetchContent_MakeAvailable(imguicolortextedit)
add_library(IMGUICOLORTEXTEDIT STATIC 
    ${imguicolortextedit_SOURCE_DIR}/TextEditor.cpp
)
include_directories(${imguicolortextedit_SOURCE_DIR})
target_link_libraries(LADE PRIVATE IMGUICOLORTEXTEDIT)


# === FREETYPE SETUP ===
set(FREETYPE_VERSION "2-14-3")
FetchContent_Declare(
    freetype
    URL https://gitlab.freedesktop.org/freetype/freetype/-/archive/VER-${FREETYPE_VERSION}/freetype-VER-${FREETYPE_VERSION}.tar.gz
)
FetchContent_MakeAvailable(freetype)
include_directories(${freetype_SOURCE_DIR}/include)
target_link_libraries(LADE PRIVATE freetype)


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

set(IOSEVKA_FONT_VERSION 3.4.0)
FetchContent_Declare(
    iosevka
    URL https://github.com/ryanoasis/nerd-fonts/releases/download/v${IOSEVKA_FONT_VERSION}/Iosevka.zip
)
FetchContent_MakeAvailable(iosevka)
add_custom_target(IOSEVKA ALL
    COMMAND ${CMAKE_COMMAND} -E copy 
    ${iosevka_SOURCE_DIR}/IosevkaNerdFont-Regular.ttf
    ${PROJECT_BINARY_DIR}
    COMMENT "Copying IosevkaNerdFont to build..."
)
add_dependencies(LADE IOSEVKA)
