#include "core.h"
#include <filesystem>
#include <mutex>
#include <optional>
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
    auto casted_state = static_cast<State *>(state);
    cout << "INFO: refreshing directory" << endl;
    scoped_lock lock(casted_state->project_files_mutex);
    casted_state->project_files = iterate_directory_at_path(casted_state->project_path);
    return PROJECT_FILES_ITERATION_INTERVAL_MS;
}

} // namespace LADE
