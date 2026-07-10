#include "core.h"
#include "SDL3/SDL_timer.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <optional>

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

std::string load_file_content(std::filesystem::path const &file_path) {
    std::ifstream file_stream(file_path);
    if (!file_stream.good()) {
        std::cerr << "broken file stream" << std::endl;
        return "<broken file stream>";
    }
    return {std::istreambuf_iterator<char>(file_stream), std::istreambuf_iterator<char>()};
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

void save_file_buffer_to_file(FileTextBuffer &buffer) {
    auto file_stream = std::ofstream(buffer.file.path(), std::ofstream::trunc);
    if (!file_stream.good()) {
        std::cerr << "broken file stream" << std::endl;
        return;
    }

    file_stream << get_editor_content(buffer.editor);
    file_stream.close();

    buffer.recently_saved = true;
}

uint16_t get_target_fps() {
    // TODO: get refresh rate of monitor
    return 240;
}

} // namespace LADE
