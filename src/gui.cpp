#include "gui.h"

#include "SDL3/SDL_video.h"
#include "TextEditor.h"
#include "core.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <filesystem>
#include <iostream>
#include <mutex>
#include <optional>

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

void save_buffer_content(FileTextBuffer &buffer) {
    // TODO: just check if buffer.file != nullopt and create a file sort of thing before continuing?
    if (auto file = buffer.file) {
        save_string_to_file(get_editor_content(buffer.editor), file->path());
        buffer.recently_saved = true;
    } else {
        // TODO: some sort of popup?
    }
}

void menu_bar(State *state) {
    // ImGui::GetIO();
    if (BeginMainMenuBar()) {
        if (BeginMenuEx("File", "")) { // TODO: BeginMenuEx does not show the icon?
            if (MenuItemEx("New File", "", "Ctrl+N")) {
                std::cout << "hello" << std::endl;
            }
            if (MenuItemEx("Open File", "", "Ctrl+O")) {
                std::cout << "hello" << std::endl;
            }
            auto &most_recent_text_buffer = state->most_recent_text_buffer;
            if (MenuItemEx("Save File", "", "Ctrl+S", false, most_recent_text_buffer != nullptr)) {
                save_buffer_content(*most_recent_text_buffer);
            }
            if (MenuItemEx("Save All", "", "Ctrl+Shift+S", false, state->open_text_buffers.size() > 0)) {
                for (auto &buf : state->open_text_buffers) {
                    save_buffer_content(buf);
                }
            }
            EndMenu();
        }
        if (BeginMenuEx("Tools", "")) {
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

void get_text_buffer_for_file(State *state, fs::directory_entry &file) {
    static const bool TABS = true;

    FileTextBuffer *buffer = nullptr;

    // no matter what, we should just look if there is an existing buffer for same file. if one is found, just set focus to it.
    for (auto &buf : state->open_text_buffers) {
        if (buf.file == file) {
            buffer = &buf;
            break;
        }
    }
    if (buffer != nullptr) { // i.e. a buffer for the same file was found
        SetWindowFocus(buffer->editor_window_name.c_str());
        return;
    }

    // if we are not using tabs, use the first buffer from the list of open buffers
    if (!TABS) {
        buffer = state->open_text_buffers.size() > 0 ? &state->open_text_buffers.front() : nullptr;
    }

    if (buffer == nullptr) { // i.e. there are no open text editors, or we are not using tabs
        auto editor = TextEditor();
        editor.SetPalette(SDL_GetSystemTheme() == SDL_SYSTEM_THEME_LIGHT ? TextEditor::GetLightPalette() : TextEditor::GetDarkPalette());
        state->open_text_buffers.push_back({.editor = std::move(editor), .file = file}); // TODO: i think std::move makes sense here?
        buffer = &state->open_text_buffers.back();
    } else {
        buffer->file = file;
    }
    // whatever comes after "###" is given as the actual ID.
    // this should be file paths, as they are unique, unlike file names.
    // TODO: i don't think it is necessary to check buffer.file because this function assumes that the file input is valid 
    buffer->editor_window_name = file.path().filename().string() + "###" + file.path().string();
    buffer->editor.SetText(load_file_to_string(buffer->file->path()));

    // TODO: not sure if it should always dock? maybe only if its a brand new window, but it breaks if moved into conditional...
    DockBuilderDockWindow(buffer->editor_window_name.c_str(), DOCK_RIGHT_ID);
}

bool text_buffer_window(State *state, FileTextBuffer &buffer) {
    // find out if the file has unsaved changes. should be more optimized...
    // TODO: idk about this unpacking in the if statement...
    if (auto file = buffer.file; buffer.editor.IsTextChanged() || buffer.recently_saved) {
        if (load_file_to_string(buffer.file->path()) != get_editor_content(buffer.editor)) {
            buffer.unsaved_changes = true;
        } else {
            buffer.unsaved_changes = false;
        }
        buffer.recently_saved = false;
    }

    ImGuiWindowFlags window_flags = 0;
    if (buffer.unsaved_changes) {
        window_flags |= ImGuiWindowFlags_UnsavedDocument;
    }

    bool open = true;
    // actual text buffer window
    Begin(buffer.editor_window_name.c_str(), &open, window_flags);
    // TODO: SDL3 requirement? see https://github.com/ocornut/imgui/issues/8584
    // could also be necessary that this moves to line 770 of `TextEditor.cpp`
    auto &f = ImGui::GetCurrentContext()->PlatformImeData;
    f.WantVisible = true;
    f.WantTextInput = true;
    // end SDL3 requirement

    PushFont(state->text_buffer_font);
    buffer.editor.Render(buffer.editor_window_name.c_str());
    PopFont();
    if (IsWindowFocused() || buffer.editor.HasSelection()) {
        state->most_recent_text_buffer = &buffer;
    }
    End();
    return open;
}

void text_buffers(State *state) {
    static const char *modal_name = "Save changes?"; // also used as window ID for the modal
    static int modal_buffer_index = -1;              // index of the to-be-closed buffer in the array

    // creating all the individual tabs (windows). if a text buffer window returns false, it means it is trying to be closed.
    for (auto i = 0; i < state->open_text_buffers.size(); i++) {
        if (!text_buffer_window(state, state->open_text_buffers.at(i))) {
            // std::cout << state->most_recent_text_buffer->file << std::endl;
            if (state->open_text_buffers.at(i).unsaved_changes) {
                OpenPopup(modal_name);
                modal_buffer_index = i;
            } else {
                state->open_text_buffers.erase(state->open_text_buffers.begin() + i);
                state->most_recent_text_buffer = nullptr;
            }
        }
    }

    // the modal for closing a file which has unsaved changes
    SetNextWindowPos(GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (BeginPopupModal(modal_name, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        assert(modal_buffer_index > -1 && modal_buffer_index < state->open_text_buffers.size());

        Text("You are trying to close a file which contains unsaved changes.\nDo you want to save the changes before closing the file?");
        Separator();

        if (Button("Yes")) {
            auto &buffer = state->open_text_buffers.at(modal_buffer_index);
            save_buffer_content(buffer);
            state->open_text_buffers.erase(state->open_text_buffers.begin() + modal_buffer_index);
            state->most_recent_text_buffer = nullptr;
            modal_buffer_index = -1;
            CloseCurrentPopup();
        }
        SameLine();
        if (Button("No")) {
            state->open_text_buffers.erase(state->open_text_buffers.begin() + modal_buffer_index);
            state->most_recent_text_buffer = nullptr;
            modal_buffer_index = -1;
            CloseCurrentPopup();
        }
        SameLine();
        if (Button("Cancel")) {
            modal_buffer_index = -1;
            CloseCurrentPopup();
        }
        SetItemDefaultFocus();

        EndPopup();
    }
}

void file_tree_entry(State *state, DirectoryEntryWithChildren &directory_entry) {
    auto is_directory = directory_entry.entry.is_directory();

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanFullWidth;
    if (!is_directory) {
        flags |= ImGuiTreeNodeFlags_Leaf;
    }
    if (TreeNodeEx(directory_entry.entry.path().filename().string().c_str(), flags)) { // TODO: surely the name can be converted in a less awful way...
        if (is_directory && directory_entry.children != std::nullopt) {
            for (auto &child : directory_entry.children.value()) {
                file_tree_entry(state, child);
            }
        } else {
            if (ImGui::IsItemActivated()) {
                get_text_buffer_for_file(state, directory_entry.entry);
            }
        }
        TreePop();
    }
}

void file_tree_window(State *state) {
    Begin(WINDOW_FILE_TREE);
    {
        std::lock_guard lock(state->project_files_mutex);
        for (auto &directory_entry : state->project_files) {
            file_tree_entry(state, directory_entry);
        }
    }
    End();
}

void shortcuts(State *state) {
    // saving shortcuts - TODO: use Action system
    auto &most_recent_text_buffer = state->most_recent_text_buffer;
    if (state->most_recent_text_buffer != nullptr) {
        if (Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal)) {
            save_buffer_content(*most_recent_text_buffer);
        }
    }

    if (state->open_text_buffers.size() > 0) {
        if (Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S, ImGuiInputFlags_RouteGlobal)) {
            for (auto &buf : state->open_text_buffers) {
                save_buffer_content(buf);
            }
        }
    }

    // font size shortcuts
    {
        static const auto change_amount = 0.1f;
        static const auto min_scale = 0.1f;

        if (consume_action(state->action_map, ACTION_INCREASE_BUFFER_FONT_SIZE)) {
            state->text_buffer_font->Scale += change_amount;
        }
        if (consume_action(state->action_map, ACTION_DECREASE_BUFFER_FONT_SIZE) && state->text_buffer_font->Scale > min_scale) {
            state->text_buffer_font->Scale -= change_amount;
        }
        if (consume_action(state->action_map, ACTION_RESET_BUFFER_FONT_SIZE)) {
            state->text_buffer_font->Scale = 1.0f;
        }

        // the mouse wheel font scaling is not done through the Action system, but using Dear ImGui shortcuts instead.
        if (Shortcut(ImGuiMod_Ctrl | ImGuiKey_MouseWheelY, ImGuiInputFlags_RouteGlobal)) {
            auto &io = ImGui::GetIO();
            if (io.MouseWheel > 0) {
                state->text_buffer_font->Scale += change_amount;
            } else if (io.MouseWheel < 0 && state->text_buffer_font->Scale > min_scale) {
                state->text_buffer_font->Scale -= change_amount;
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

    text_buffers(state);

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
