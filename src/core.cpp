#include "core.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>

using namespace std;
namespace fs = filesystem;

namespace LADE {

vector<fs::directory_entry> iterate_directory_at_path(fs::path *root_path) {
    vector<fs::directory_entry> result {};
    map<const fs::path *, vector<fs::directory_entry *>> map {};
    for (auto &entry : fs::recursive_directory_iterator(*root_path)) {
        result.push_back(entry);
    }
    return result;
}

map<const fs::path *, vector<fs::directory_entry *>> build_project_files_map(State *state) {
    map<const fs::path *, vector<fs::directory_entry *>> result {};
    vector<fs::directory_entry *> root_children {};
    auto f = state->project_files.size();
    for (auto &entry : state->project_files) {
        if (entry.path().parent_path() == state->project_path) {
            root_children.push_back(&entry);
        }

        if (!entry.is_directory()) {
            continue;
        }

        vector<fs::directory_entry *> children {};
        for (auto &other_entry : state->project_files) {
            if (other_entry.path().parent_path() == entry.path()) {
                children.push_back(&other_entry);
            }
        }
        result[&entry.path()] = children;
    }
    result[&state->project_path] = root_children;
    return result;
}

uint32_t project_files_iteration_callback(void *state, SDL_TimerID timer_id, uint32_t interval) {
    // TODO: lock after iterating directory (i.e. dir iter -> lock -> set new project files -> return)
    auto casted_state = static_cast<State *>(state);
    auto iteration_result = iterate_directory_at_path(&casted_state->project_path);
    cout << "INFO: refreshing directory" << endl;
    scoped_lock lock(casted_state->project_files_mutex);
    casted_state->project_files = iterate_directory_at_path(&casted_state->project_path);
    casted_state->project_files_map = build_project_files_map(casted_state);
    return PROJECT_FILES_ITERATION_INTERVAL_MS;
}

void save_editor_content_to_file(TextEditor &editor, std::filesystem::directory_entry &file) {
    auto file_stream = std::ofstream(file.path(), std::ofstream::trunc);
    if (!file_stream.good()) {
        std::cerr << "broken file stream" << std::endl;
        return;
    }

    file_stream << editor.GetText();
    file_stream.close();
}

} // namespace LADE
