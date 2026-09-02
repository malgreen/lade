#include "core.h"
#include "imgui_internal.h"
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace std;
namespace fs = filesystem;

namespace LADE {

vector<DirectoryEntryWithChildren> iterate_directory_at_path(fs::path path) {
    vector<DirectoryEntryWithChildren> result;
    for (auto &entry : fs::directory_iterator(path)) {
        result.push_back(DirectoryEntryWithChildren{
            .entry = entry,
            .children = entry.is_directory() ? optional<vector<DirectoryEntryWithChildren>>(iterate_directory_at_path(entry.path())) : nullopt,
        });
    }
    return result;
}

uint32_t project_files_iteration_callback(void *state, SDL_TimerID timer_id, uint32_t interval) {
    auto start = SDL_GetTicks();
    auto casted_state = static_cast<State *>(state);
    auto iter_result = iterate_directory_at_path(casted_state->project_path);
    scoped_lock lock(casted_state->project_files_mutex);
    casted_state->project_files = std::move(iter_result);
    auto end = SDL_GetTicks();
    cout << "INFO: refreshing directory took " << end - start << "ms" << endl;
    return PROJECT_FILES_ITERATION_INTERVAL_MS;
}

std::string get_editor_content(TextEditor &editor) {
    // this is necessary because .GetText() returns an extra newline
    std::string result = editor.GetText();
    auto newline_index = result.find_last_of('\n');
    if (newline_index != std::string::npos) {
        result.erase(newline_index, 1);
    }
    return result;
}

std::string load_file_to_string(std::filesystem::path const &file_path) {
    std::ifstream file_stream(file_path);
    if (!file_stream.good()) {
        std::cerr << "broken file stream" << std::endl;
        return "<broken file stream>";
    }
    return {std::istreambuf_iterator<char>(file_stream), std::istreambuf_iterator<char>()};
}

void save_string_to_file(std::string input, const std::filesystem::path &file_path) {
    auto file_stream = std::ofstream(file_path, std::ofstream::trunc);
    if (!file_stream.good()) {
        std::cerr << "broken file stream" << std::endl;
        return;
    }

    file_stream << input;
    file_stream.close();
}

uint16_t get_target_fps(SDL_Window *window) {
    auto display_mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));

    return static_cast<uint16_t>(display_mode->refresh_rate);
}


/// The idea is that we need to apply scaling to a fresh style due to the `ScaleAllSizes` function being "lossy".
/// This means that we need an unscaled copy of whatever style we are using in order to apply scaling.
/// (enables us to react to monitor changes or DPI changes)
void apply_style_and_scaling(SDL_Window *window, ImGuiStyle unscaled_style) {

    auto gui_scale = SDL_GetDisplayContentScale(SDL_GetDisplayForWindow(window));
    
    ImGuiStyle scaled_style = unscaled_style;
    
    scaled_style.ScaleAllSizes(gui_scale);
    scaled_style.FontScaleDpi = gui_scale;

    ImGui::GetCurrentContext()->Style = scaled_style;
}

std::map<Action, bool> get_default_action_map() {
    std::map<Action, bool> result{};

    // should return all usable actions
    for (auto i = ACTION_ENUM_START + 1; i < ACTION_ENUM_END; i++) {
        result.insert({static_cast<Action>(i), false});
    }

    return result;
}

std::map<std::set<SDL_Keycode>, Action> get_default_action_shortcuts() {
    return {
        // font shortcuts
        {{SDLK_LCTRL, SDLK_PLUS}, ACTION_INCREASE_BUFFER_FONT_SIZE},
        {{SDLK_LCTRL, SDLK_MINUS}, ACTION_DECREASE_BUFFER_FONT_SIZE},
        {{SDLK_LCTRL, SDLK_0}, ACTION_RESET_BUFFER_FONT_SIZE},
        {{SDLK_LCTRL, SDLK_N}, ACTION_NEW_FILE},
        {{SDLK_LCTRL, SDLK_O}, ACTION_OPEN_FILE},
    };
}

bool consume_action(std::map<Action, bool> &action_map, Action action) {
    if (!action_map.at(action)) {
        return false;
    }

    action_map.at(action) = false;
    return true;
};

} // namespace LADE
