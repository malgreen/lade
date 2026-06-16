#ifndef __CORE_H__
#define __CORE_H__

#include "SDL3/SDL_timer.h"
#include "imgui.h"
#include <TextEditor.h>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

namespace LADE {

const uint32_t PROJECT_FILES_ITERATION_INTERVAL_MS = 1000;

struct FileTextBuffer {
    std::filesystem::directory_entry file;
    TextEditor editor;
    std::string editor_window_name; // TODO: maybe change to c string?
};

struct State {
    std::string project_name;
    std::filesystem::path project_path;
    // std::vector<DirectoryEntryWithChildren> project_files;
    std::vector<std::filesystem::directory_entry> project_files;
    std::map<const std::filesystem::path *, std::vector<std::filesystem::directory_entry *>> project_files_map;
    std::mutex project_files_mutex;
    ImFont *gui_font;
    ImFont *text_buffer_font;
    std::vector<FileTextBuffer *> open_text_buffers;
    FileTextBuffer *most_recent_text_buffer;
};

std::vector<std::filesystem::directory_entry> iterate_directory_at_path(std::filesystem::path *root_path);

std::map<const std::filesystem::path *, std::vector<std::filesystem::directory_entry *>> build_project_files_map(State *state);

uint32_t project_files_iteration_callback(void *state, SDL_TimerID timer_id, uint32_t interval);

void save_editor_content_to_file(TextEditor &editor, std::filesystem::directory_entry &file);

} // namespace LADE

#endif // __CORE_H__
