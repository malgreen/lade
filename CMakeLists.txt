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
    src/core/serialization.cpp
)


# === SDL SETUP ===
set(SDL_VERSION 3.4.8)
set(SDL_SRC_DIR thirdparty/SDL)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
add_subdirectory(${SDL_SRC_DIR} EXCLUDE_FROM_ALL)
include_directories(${SDL_SRC_DIR}/include)
target_link_libraries(LADE PRIVATE SDL3::SDL3)


# === IMGUI SETUP ===
set(IMGUI_VERSION 1.93.1-docking)
set(IMGUI_SRC_DIR thirdparty/ImGui)
add_compile_definitions(IMGUI_ENABLE_FREETYPE)
add_library(IMGUI STATIC
    ${IMGUI_SRC_DIR}/imgui.cpp
    ${IMGUI_SRC_DIR}/imgui_demo.cpp
    ${IMGUI_SRC_DIR}/imgui_draw.cpp
    ${IMGUI_SRC_DIR}/imgui_tables.cpp
    ${IMGUI_SRC_DIR}/imgui_widgets.cpp
    ${IMGUI_SRC_DIR}/backends/imgui_impl_sdl3.cpp
    ${IMGUI_SRC_DIR}/backends/imgui_impl_sdlgpu3.cpp
    ${IMGUI_SRC_DIR}/misc/freetype/imgui_freetype.cpp
)
include_directories(
	${IMGUI_SRC_DIR}
	${IMGUI_SRC_DIR}/backends
	${IMGUI_SRC_DIR}/misc/freetype
)
target_link_libraries(LADE PRIVATE IMGUI)


# === IMGUICOLORTEXTEDIT SETUP ===
set(IMGUICOLORTEXTEDIT_VERSION 1.93.1-docking)
set(IMGUICOLORTEXTEDIT_SRC_DIR thirdparty/ImGuiColorTextEdit)
add_library(IMGUICOLORTEXTEDIT STATIC
    ${IMGUICOLORTEXTEDIT_SRC_DIR}/TextEditor.cpp
	${IMGUICOLORTEXTEDIT_SRC_DIR}/TextDiff.cpp
)
include_directories(
	${IMGUICOLORTEXTEDIT_SRC_DIR}
	${IMGUICOLORTEXTEDIT_SRC_DIR}/extras
	${IMGUICOLORTEXTEDIT_SRC_DIR}/languages
)
target_link_libraries(LADE PRIVATE IMGUICOLORTEXTEDIT)


# === FREETYPE SETUP ===
set(FREETYPE_VERSION "2.15.0")
set(FREETYPE_SRC_DIR thirdparty/freetype)
add_subdirectory(${FREETYPE_SRC_DIR} EXCLUDE_FROM_ALL)
include_directories(${FREETYPE_SRC_DIR}/include)
target_link_libraries(LADE PRIVATE freetype)


# === FONTS ===
set(NERD_FONT_VERSION 3.5.1)

set(ARIMONERDFONT_DIR thirdparty/ArimoNerdFont)
add_custom_target(ARIMO ALL
    COMMAND ${CMAKE_COMMAND} -E copy
    ${PROJECT_SOURCE_DIR}/${ARIMONERDFONT_DIR}/ArimoNerdFont-Regular.ttf
    ${PROJECT_BINARY_DIR}
    COMMENT "Copying ArimoNerdFont to build..."
)
add_dependencies(LADE ARIMO)

set(COMMITMONONERDFONT_DIR thirdparty/CommitMonoNerdFont)
add_custom_target(COMMITMONO ALL
    COMMAND ${CMAKE_COMMAND} -E copy
    ${PROJECT_SOURCE_DIR}/${COMMITMONONERDFONT_DIR}/CommitMonoNerdFont-Regular.otf
    ${PROJECT_BINARY_DIR}
    COMMENT "Copying CommitMonoNerdFont to build..."
)
add_dependencies(LADE COMMITMONO)

add_custom_target(LICENSES ALL
    COMMAND ${CMAKE_COMMAND} -E copy
    ${PROJECT_SOURCE_DIR}/LICENSE.txt
    ${PROJECT_BINARY_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy
    ${PROJECT_SOURCE_DIR}/THIRDPARTY_LICENSES.txt
    ${PROJECT_BINARY_DIR}
    COMMENT "Copying licenses to build..."
)
add_dependencies(LADE LICENSES)
