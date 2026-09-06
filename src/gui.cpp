#include "gui.h"

#include "SDL3/SDL_dialog.h"
#include "SDL3/SDL_error.h"
#include "SDL3/SDL_video.h"
#include "TextEditor.h"
#include "core.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <cstdint>
#include <filesystem>
#include <format>
#include <iostream>
#include <mutex>
#include <optional>

using namespace ImGui;
namespace fs = std::filesystem;

namespace LADE {

// features
const bool USE_TABS = true;

// widget names
const auto WINDOW_FILE_TREE = "";

// widget IDs
static ImGuiID TEXT_BUFFER_ID = 0;

static ImGuiID DOCKSPACE_ROOT_ID = 0; // set during layout()
static ImGuiID DOCK_LEFT_ID = 0;      // set during layout()
static ImGuiID DOCK_RIGHT_ID = 0;     // set during layout()

// window toggles
static bool SHOW_DEMO = false;

static void SDLCALL save_file_callback(void *userdata, const char *const *filelist, int filter) {
    // I guess filelist is a constant pointer to an array of constant chars (i.e. an array of array of chars)
    // this means that we can do pointer arithmetic on it, i.e. filelist[0] is the first file path
    // or if we do filepath++, we get the next pointer the next time we access it.
    if (!filelist) {
        std::cout << "SDL error: " << SDL_GetError() << std::endl;
        return;
    } else if (!*filelist) {
        std::cout << "no file path returned from dialog" << std::endl;
        return;
    }

    auto file_path = *filelist; // get the first path
    auto *buffer = static_cast<FileTextBuffer *>(userdata);
    buffer->file = std::filesystem::directory_entry(file_path);
    save_string_to_file(get_editor_content(buffer->editor), file_path);
    buffer->recently_saved = true;
    buffer->editor_window_name = std::format("{}###{}", buffer->file.value().path().filename().string(), buffer->editor_id);
}

static const SDL_DialogFileFilter save_file_filters[] = {{"All files", "*"}};

void save_buffer_content(State *state, FileTextBuffer &buffer) {
    if (auto file = buffer.file) {
        save_string_to_file(get_editor_content(buffer.editor), file->path());
        buffer.recently_saved = true;
    } else {
        // TODO: improve optional usage...
        auto start_path = get_project_or_home_directory(state);
        if (!start_path) {
            return;
        }
        start_path.emplace(start_path.value_or("/") / "untitled.txt");

        SDL_ShowSaveFileDialog(save_file_callback, &buffer, state->main_window, static_cast<const SDL_DialogFileFilter *>(save_file_filters), SDL_arraysize(save_file_filters), start_path.value().string().c_str());
    }
}

// NOTE: icons mainly use `nf-fa-*`, i.e. NerdFont FontAwesome icons
void menu_bar(State *state) {
    // ImGui::GetIO();
    if (BeginMainMenuBar()) {
        if (BeginMenuEx("File", "")) { // TODO: BeginMenuEx does not show the icon?
            if (MenuItemEx("New File", "", "Ctrl+N")) {
                state->action_map.at(ACTION_NEW_FILE) = true;
            }

            Separator();
            if (MenuItemEx("Open File", "", "Ctrl+O")) {
                state->action_map.at(ACTION_OPEN_FILE) = true;
            }
            if (MenuItemEx("Open Directory", "", "Ctrl+Shift+O")) {
                state->action_map.at(ACTION_OPEN_DIRECTORY) = true;
            }

            Separator();
            auto &most_recent_text_buffer = state->most_recent_text_buffer;
            if (MenuItemEx("Save File", "", "Ctrl+S", false, most_recent_text_buffer != nullptr)) {
                save_buffer_content(state, *most_recent_text_buffer);
            }
            if (MenuItemEx("Save All", "", "Ctrl+Shift+S", false, state->open_text_buffers.size() > 0)) {
                for (auto &buf : state->open_text_buffers) {
                    save_buffer_content(state, buf);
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

void untitled_text_buffer(State *state) {
    static std::uint32_t UNTITLED_TEXT_BUFFER_ID = 0; // i think 4294967296 should be enough possible untitled buffers

    auto editor = TextEditor();
    editor.SetPalette(SDL_GetSystemTheme() == SDL_SYSTEM_THEME_LIGHT ? TextEditor::GetLightPalette() : TextEditor::GetDarkPalette());

    std::string name = std::format("untitled {}###{}", UNTITLED_TEXT_BUFFER_ID, TEXT_BUFFER_ID);
    state->open_text_buffers.push_back({
        .editor = std::move(editor),
        .editor_window_name = name,
        .editor_id = TEXT_BUFFER_ID,
        .file = std::nullopt,
        .recently_saved = false,
        .unsaved_changes = true,
    });
    TEXT_BUFFER_ID += 1;
    UNTITLED_TEXT_BUFFER_ID += 1;
    DockBuilderDockWindow(name.c_str(), DOCK_RIGHT_ID);
}

void get_text_buffer_for_file(State *state, fs::directory_entry &file) {
    // TODO: this function is a bit messy imo
    FileTextBuffer *buffer = nullptr;
    bool dock = false;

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
    if (!USE_TABS) {
        buffer = state->open_text_buffers.size() > 0 ? &state->open_text_buffers.front() : nullptr;
    }

    if (buffer == nullptr) { // i.e. there are no open text editors, or we are not using tabs
        auto editor = TextEditor();
        editor.SetPalette(SDL_GetSystemTheme() == SDL_SYSTEM_THEME_LIGHT ? TextEditor::GetLightPalette() : TextEditor::GetDarkPalette());
        state->open_text_buffers.push_back({.editor = std::move(editor), // TODO: i think std::move makes sense here?
                                            .editor_id = TEXT_BUFFER_ID,
                                            .file = file});
        TEXT_BUFFER_ID += 1;
        buffer = &state->open_text_buffers.back();
        dock = true;
    } else {
        buffer->file = file;
    }
    // whatever comes after "###" is given as the actual ID.
    // this is the id from the editor_id field on the buffers. controlled with the static TEXT_BUFFER_ID.
    // TODO: i don't think it is necessary to check buffer.file because this function assumes that the file input is valid

    buffer->editor_window_name = std::format("{}###{}", file.path().filename().string(), buffer->editor_id);
    buffer->editor.SetText(load_file_to_string(buffer->file->path()));

    if (dock) {
        DockBuilderDockWindow(buffer->editor_window_name.c_str(), DOCK_RIGHT_ID);
    }
}

bool text_buffer_window(State *state, FileTextBuffer &buffer) {
    // find out if the file has unsaved changes. should be more optimized...
    if (buffer.file != std::nullopt && (buffer.editor.IsTextChanged() || buffer.recently_saved)) {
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
            save_buffer_content(state, buffer);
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
    if (!state->project) {
        return;
    }
    Begin(WINDOW_FILE_TREE);
    {
        std::lock_guard lock(state->project->project_files_mutex);
        for (auto &directory_entry : state->project->project_files) {
            file_tree_entry(state, directory_entry);
        }
    }
    EndChild();
}

static void SDLCALL open_file_callback(void *userdata, const char *const *filelist, int filter) {
    if (!filelist) {
        std::cout << "SDL error: " << SDL_GetError() << std::endl;
        return;
    } else if (!*filelist) {
        std::cout << "no file path returned from dialog" << std::endl;
        return;
    }

    auto *state = static_cast<State *>(userdata);
    // auto files = static_cast<const **char[]>(filelist);
    int i = 0;
    while (filelist[i] != nullptr) {
        auto file = fs::directory_entry(filelist[i]);
        get_text_buffer_for_file(state, file);
        i++;
    }
}

static const SDL_DialogFileFilter open_file_filters[] = {{"All files", "*"}};

void open_file(State *state) {
    auto start_path = get_project_or_home_directory(state);
    if (!start_path) {
        return;
    }
    SDL_ShowOpenFileDialog(open_file_callback, state, state->main_window, static_cast<const SDL_DialogFileFilter *>(open_file_filters), SDL_arraysize(open_file_filters), start_path.value_or("/").string().c_str(), true);
}

static void SDLCALL open_directory_callback(void *userdata, const char *const *filelist, int filter) {
    if (!filelist) {
        std::cout << "SDL error: " << SDL_GetError() << std::endl;
        return;
    } else if (!*filelist) {
        std::cout << "INFO: no directory path returned from dialog" << std::endl;
        return;
    }

    auto *state = static_cast<State *>(userdata);
    change_project(state, *filelist);
}

void open_directory(State *state) {
    auto start_path = get_project_or_home_directory(state);
    if (!start_path) {
        return;
    }
    SDL_ShowOpenFolderDialog(open_directory_callback, state, state->main_window, start_path.value_or("/").string().c_str(), false);
}

void actions(State *state) {
    if (consume_action(state->action_map, ACTION_NEW_FILE)) {
        // we want to create a new file.
        untitled_text_buffer(state);
    }

    if (consume_action(state->action_map, ACTION_OPEN_FILE)) {
        open_file(state);
    }
    if (consume_action(state->action_map, ACTION_OPEN_DIRECTORY)) {
        open_directory(state);
    }
}

void shortcuts(State *state) {
    // saving shortcuts
    // TODO: use Action system
    auto &most_recent_text_buffer = state->most_recent_text_buffer;
    if (state->most_recent_text_buffer != nullptr) {
        if (Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal)) {
            save_buffer_content(state, *most_recent_text_buffer);
        }
    }

    if (state->open_text_buffers.size() > 0) {
        if (Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S, ImGuiInputFlags_RouteGlobal)) {
            for (auto &buf : state->open_text_buffers) {
                save_buffer_content(state, buf);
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
    actions(state);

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
