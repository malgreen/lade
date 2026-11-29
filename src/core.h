#ifndef __CORE_H__
#define __CORE_H__

#include "SDL3/SDL_keycode.h"
#include "SDL3/SDL_timer.h"
#include "SDL3/SDL_video.h"
#include "imgui.h"
#include <TextEditor.h>
#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace LADE {

const uint32_t PROJECT_FILES_ITERATION_INTERVAL_MS = 1000;

struct DirectoryEntryWithChildren {
    std::filesystem::directory_entry entry;
    std::optional<std::vector<DirectoryEntryWithChildren>> children;
};

struct FileTextBuffer {
    TextEditor editor;
    std::string editor_window_name; // TODO: maybe change to c string?
    ImGuiID editor_id;
    std::optional<std::filesystem::directory_entry> file;
    bool recently_saved;
    bool unsaved_changes;
};

enum Action { // TODO: use `enum class` :)
    ACTION_ENUM_START = -1,

    ACTION_INCREASE_BUFFER_FONT_SIZE,
    ACTION_DECREASE_BUFFER_FONT_SIZE,
    ACTION_RESET_BUFFER_FONT_SIZE,
    ACTION_NEW_FILE,
    ACTION_SAVE_FILE,
    ACTION_SAVE_ALL_FILES,
    ACTION_OPEN_FILE,
    ACTION_OPEN_DIRECTORY,

    ACTION_ENUM_END,
};
// TODO: consider below
// using ActionMap = std::map<Action, bool>;

struct Project {
    std::string project_name;
    std::filesystem::path project_path;
    std::vector<DirectoryEntryWithChildren> project_files;
    std::mutex project_files_mutex;
    SDL_TimerID project_files_iteration_timer;
};

struct State {
    SDL_Window *main_window;
    std::optional<Project> project;
    ImFont *gui_font;
    ImFont *text_buffer_font;
    ImGuiStyle unscaled_style;
    std::vector<FileTextBuffer> open_text_buffers;
    FileTextBuffer *most_recent_text_buffer; // because we are not allowed to use std::optional<T&>...
    std::map<Action, bool> action_map;
    std::map<std::set<SDL_Keycode>, Action> action_shortcuts;
};

std::vector<DirectoryEntryWithChildren> iterate_directory_at_path(std::filesystem::path path);

uint32_t project_files_iteration_callback(void *state, SDL_TimerID timer_id, uint32_t interval);

std::string get_editor_content(TextEditor &editor);
std::string load_file_to_string(std::filesystem::path const &file_path);
void save_string_to_file(std::string input, const std::filesystem::path &file_path);
std::optional<std::filesystem::path> get_project_or_home_directory(State *state);
void change_project(State *state, const std::filesystem::path &project_path);

uint16_t get_target_fps(SDL_Window *window);
void apply_style_and_scaling(SDL_Window *window, ImGuiStyle unscaled_style);

std::map<Action, bool> get_default_action_map();
std::map<std::set<SDL_Keycode>, Action> get_default_action_shortcuts();

/// Check if an action is activated, and consume it (i.e. set it to false) if it is.
bool consume_action(std::map<Action, bool> &action_map, Action action);

} // namespace LADE

#endif // __CORE_H__
