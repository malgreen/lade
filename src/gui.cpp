#include "gui.h"

#include "SDL3/SDL_video.h"
#include "TextEditor.h"
#include "core.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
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

static bool SHOW_DEMO = false;

void menu_bar(State *state) {
    // ImGui::GetIO();
    if (BeginMainMenuBar()) {
        if (BeginMenu("File")) {
            if (MenuItem("New File", "Ctrl+N")) {
                std::cout << "hello" << std::endl;
            }
            if (MenuItem("Open File", "Ctrl+O")) {
                std::cout << "hello" << std::endl;
            }
            auto *most_recent_text_buffer = state->most_recent_text_buffer;
            if (MenuItem("Save File", "Ctrl+S", false, most_recent_text_buffer != nullptr)) {
                save_editor_content_to_file(most_recent_text_buffer->editor, most_recent_text_buffer->file);
            }
            if (MenuItem("Save All", "Ctrl+Shift+S", false, state->open_text_buffers.size() > 0)) {
                for (auto *buf : state->open_text_buffers) {
                    save_editor_content_to_file(buf->editor, buf->file);
                }
            }
            EndMenu();
        }
        if (BeginMenu("Tools")) {
            // if (MenuItem("ImGuiDemo")) {
            if (MenuItemEx("ImGuiDemo", "")) {
                SHOW_DEMO = !SHOW_DEMO;
            }
            EndMenu();
        }
        if (Button("Run!")) {
            std::cout << "Running..." << std::endl;
        }
        EndMainMenuBar();
    }
}

void get_text_buffer_for_file(State *state, fs::directory_entry file) {
    static const bool TABS = true;

    FileTextBuffer *buffer = nullptr;

    // no matter what, we should just look if there is an existing buffer for same file. if one is found, just set focus to it.
    for (auto *buf : state->open_text_buffers) {
        if (buf->file == file) {
            buffer = buf;
            break;
        }
    }
    if (buffer != nullptr) { // i.e. a buffer for the same file was found
        SetWindowFocus(buffer->editor_window_name.c_str());
        return;
    }

    // if we are not using tabs, use the first buffer from the list of open buffers
    if (!TABS) {
        buffer = state->open_text_buffers.size() > 0 ? state->open_text_buffers.front() : nullptr;
    }

    if (buffer == nullptr) { // i.e. there are no open text editors, or we are not using tabs
        auto editor = TextEditor();
        editor.SetPalette(SDL_GetSystemTheme() == SDL_SYSTEM_THEME_LIGHT ? TextEditor::GetLightPalette() : TextEditor::GetDarkPalette());
        buffer = new FileTextBuffer{
            .file = file,
            .editor = editor,
            .editor_window_name = file.path().filename().string(),
        };
        state->open_text_buffers.push_back(buffer);
    } else {
        buffer->file = file;
        buffer->editor_window_name = file.path().filename().string();
    }

    // actual file content stuff
    // TODO: move to core.cpp?
    std::ifstream file_stream(buffer->file.path());
    if (!file_stream.good()) {
        std::cerr << "broken file stream" << std::endl;
        return;
    }
    std::string file_content{std::istreambuf_iterator<char>(file_stream), std::istreambuf_iterator<char>()};
    buffer->editor.SetText(file_content);

    // TODO: not sure if it should always dock? maybe only if its a brand new window, but it breaks if moved into conditional...
    DockBuilderDockWindow(buffer->editor_window_name.c_str(), DOCK_RIGHT_ID);
    SetWindowFocus(buffer->editor_window_name.c_str());
}

void text_buffer_window(State *state, FileTextBuffer *buffer) {
    Begin(buffer->editor_window_name.c_str());
    // TODO: SDL3 requirement? see https://github.com/ocornut/imgui/issues/8584
    // could also be necessary that this moves to line 770 of `TextEditor.cpp`
    auto &f = ImGui::GetCurrentContext()->PlatformImeData;
    f.WantVisible = true;
    f.WantTextInput = true;
    // end SDL3 requirement

    PushFont(state->text_buffer_font);
    buffer->editor.Render(buffer->editor_window_name.c_str());
    PopFont();
    if (IsWindowFocused() || buffer->editor.HasSelection()) {
        state->most_recent_text_buffer = buffer;
    }
    End();
}

void file_tree_entry(State *state, fs::directory_entry &dir_entry) {
    auto is_directory = dir_entry.is_directory();

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanFullWidth;
    if (!is_directory) {
        flags |= ImGuiTreeNodeFlags_Leaf;
    }
    if (TreeNodeEx(dir_entry.path().filename().string().c_str(), flags)) { // TODO: surely the name can be converted in a less awful way...
        if (is_directory) {
            for (auto *child_entry : state->project_files_map[&dir_entry.path()]) {
                file_tree_entry(state, *child_entry);
            }
            // for (auto &other_entry : state->project_files) {
            //     if (other_entry.path().parent_path() == dir_entry.path()) {
            //         file_tree_entry(state, other_entry);
            //     }
            // }
        } else {
            if (ImGui::IsItemClicked()) {
                get_text_buffer_for_file(state, dir_entry);
            }
        }
        TreePop();
    }
}

void file_tree_window(State *state) {
    // TODO: the current way of doing this is kind of slow...
    Begin(WINDOW_FILE_TREE);
    {
        std::lock_guard lock(state->project_files_mutex);
        for (auto *entry : state->project_files_map[&state->project_path]) {
            file_tree_entry(state, *entry);
        }
        // for (auto &entry : state->project_files) {
        //     if (entry.path().parent_path() == state->project_path) {
        //         file_tree_entry(state, entry);
        //     }
        // }
    }
    End();
}

void shortcuts(State *state) {
    auto *most_recent_text_buffer = state->most_recent_text_buffer;
    if (state->most_recent_text_buffer != nullptr) {
        if (Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal)) {
            save_editor_content_to_file(most_recent_text_buffer->editor, most_recent_text_buffer->file);
        }
    }

    if (state->open_text_buffers.size() > 0) {
        if (Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S)) {
            for (auto *buf : state->open_text_buffers) {
                save_editor_content_to_file(buf->editor, buf->file);
            }
        }
    }
}

/// Builds the GUI - should be called every frame in the main loop.
void gui(State *state) {
    menu_bar(state);
    shortcuts(state);

    DockSpaceOverViewport(DOCKSPACE_ROOT_ID, GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    file_tree_window(state);

    for (auto open_text_buffer : state->open_text_buffers) {
        text_buffer_window(state, open_text_buffer);
    }

    if (SHOW_DEMO) {
        ShowDemoWindow();
    }

    // End();
}

/// Builds the initial layout - should be called once during initialization.
/// https://github.com/ocornut/imgui/issues/5778
void layout() {
    DOCKSPACE_ROOT_ID = DockSpaceOverViewport(DOCKSPACE_ROOT_ID, GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);
    DockBuilderRemoveNode(DOCKSPACE_ROOT_ID);
    DockBuilderAddNode(DOCKSPACE_ROOT_ID);
    DockBuilderSetNodeSize(DOCKSPACE_ROOT_ID, GetMainViewport()->Size);

    DockBuilderSplitNode(DOCKSPACE_ROOT_ID, ImGuiDir_Left, 0.2f, &DOCK_LEFT_ID, &DOCK_RIGHT_ID);

    DockBuilderDockWindow(WINDOW_FILE_TREE, DOCK_LEFT_ID);
    // DockBuilderDockWindow("TextEditor", DOCK_RIGHT_ID);
}

} // namespace LADE
