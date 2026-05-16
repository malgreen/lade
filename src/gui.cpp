#include "gui.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <filesystem>
#include <iostream>

using namespace ImGui;
namespace fs = std::filesystem;

namespace LADE {

// widget names
const auto WINDOW_FILE_TREE = "f";

// widget IDs
static ImGuiID DOCKSPACE_ROOT_ID = 0; // set during layout()
static ImGuiID DOCK_LEFT_ID = 0;      // set during layout()
static ImGuiID DOCK_RIGHT_ID = 0;     // set during layout()

void menu_bar() {
    if (BeginMainMenuBar()) {
        if (BeginMenu("File")) {
            if (MenuItem("Open", "Ctrl+O")) {
                std::cout << "hello" << std::endl;
            }
            if (MenuItem("Save", "Ctrl+S")) {
            }
            EndMenu();
        }
        if (Button("Run!")) {
            std::cout << "Running..." << std::endl;
        }
        EndMainMenuBar();
    }
}

void file_tree_entry(fs::path path) {
    for (auto &entry : fs::directory_iterator(path)) {
        auto is_directory = entry.is_directory();

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanFullWidth;
        if (!is_directory) {
            flags |= ImGuiTreeNodeFlags_Leaf;
        }

        if (TreeNodeEx(entry.path().filename().string().c_str(), flags)) { // TODO: surely the name can be converted in a less awful way...
            if (is_directory) {
                file_tree_entry(entry.path());
            } else {
            }
            TreePop();
        }
    }
}

void file_tree() {
    // TODO: this iterates directories and renders them every frame - maybe it should only iterate directories every second?
    Begin(WINDOW_FILE_TREE);
    {
        file_tree_entry(fs::current_path());
    }
    End();
}

/// Builds the GUI - should be called every frame in the main loop.
void gui() {
    menu_bar();

    DockSpaceOverViewport(DOCKSPACE_ROOT_ID, GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    // auto viewport = GetMainViewport();
    // SetNextWindowPos(viewport->WorkPos);
    // SetNextWindowSize(viewport->WorkSize);
    // SetNextWindowViewport(viewport->ID);
    // Begin("root", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBringToFrontOnFocus);
    {
        file_tree();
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
