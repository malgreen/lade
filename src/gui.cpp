#include "gui.h"

#include "imgui.h"
#include "imgui_internal.h"
#include <filesystem>
#include <iostream>
#include <mutex>

using namespace ImGui;
namespace fs = std::filesystem;

namespace LADE {

// widget names
const auto WINDOW_FILE_TREE = "";

// widget IDs
static ImGuiID DOCKSPACE_ROOT_ID = 0; // set during layout()
static ImGuiID DOCK_LEFT_ID = 0;      // set during layout()
static ImGuiID DOCK_RIGHT_ID = 0;     // set during layout()

void menu_bar() {
    if (BeginMainMenuBar()) {
        if (BeginMenu("File")) {
            if (MenuItem("New File", "Ctrl+N")) {
                std::cout << "hello" << std::endl;
            }
            if (MenuItem("Open File", "Ctrl+O")) {
                std::cout << "hello" << std::endl;
            }
            if (MenuItem("Save File", "Ctrl+S")) {
            }
            if (MenuItem("Save All", "Ctrl+Shift+S")) {
            }
            EndMenu();
        }
        if (Button("Run!")) {
            std::cout << "Running..." << std::endl;
        }
        EndMainMenuBar();
    }
}

void file_tree_entry(DirectoryEntryWithChildren directory_entry) {
    auto is_directory = directory_entry.entry.is_directory();

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanFullWidth;
    if (!is_directory) {
        flags |= ImGuiTreeNodeFlags_Leaf;
    }
    if (TreeNodeEx(directory_entry.entry.path().filename().string().c_str(), flags)) { // TODO: surely the name can be converted in a less awful way...
        if (is_directory) {
            for (auto &child : directory_entry.children.value_or({})) {
                file_tree_entry(child);
            }
        } else {
            // open file here
        }
        TreePop();
    }
}

void file_tree(State *state) {
    // TODO: this iterates directories and renders them every frame - maybe it should only iterate directories every second?
    Begin(WINDOW_FILE_TREE);
    {
        std::lock_guard lock(state->project_files_mutex);
        for (auto &directory_entry : state->project_files) {
            file_tree_entry(directory_entry);
        }
    }
    End();
}

/// Builds the GUI - should be called every frame in the main loop.
void gui(State *state) {
    menu_bar();

    DockSpaceOverViewport(DOCKSPACE_ROOT_ID, GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    // auto viewport = GetMainViewport();
    // SetNextWindowPos(viewport->WorkPos);
    // SetNextWindowSize(viewport->WorkSize);
    // SetNextWindowViewport(viewport->ID);
    // Begin("root", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBringToFrontOnFocus);
    {
        file_tree(state);

        Begin("TEMP");
        End();
    }
    ShowDemoWindow();
    // End();
}

/// Builds the initial layout - should be called once during initialiation.
/// https://github.com/ocornut/imgui/issues/5778
void layout() {
    DOCKSPACE_ROOT_ID = DockSpaceOverViewport(DOCKSPACE_ROOT_ID, GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
    DockBuilderRemoveNode(DOCKSPACE_ROOT_ID);
    DockBuilderAddNode(DOCKSPACE_ROOT_ID);
    DockBuilderSetNodeSize(DOCKSPACE_ROOT_ID, GetMainViewport()->Size);

    DockBuilderSplitNode(DOCKSPACE_ROOT_ID, ImGuiDir_Left, 0.2f, &DOCK_LEFT_ID, &DOCK_RIGHT_ID);

    DockBuilderDockWindow(WINDOW_FILE_TREE, DOCK_LEFT_ID);
    DockBuilderDockWindow("TEMP", DOCK_RIGHT_ID);
}

} // namespace LADE
