#ifndef __CORE_H__
#define __CORE_H__

#include "SDL3/SDL_timer.h"
#include "imgui.h"
#include <TextEditor.h>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace LADE {

const uint32_t PROJECT_FILES_ITERATION_INTERVAL_MS = 1000;

struct DirectoryEntryWithChildren {
    std::filesystem::directory_entry entry;
    std::optional<std::vector<DirectoryEntryWithChildren>> children;
};

struct FileTextBuffer {
    std::filesystem::directory_entry file;
    TextEditor editor;
    std::string editor_window_name; // TODO: maybe change to c string?
    bool recently_saved;
};

struct State {
    std::string project_name;
    std::filesystem::path project_path;
    std::vector<DirectoryEntryWithChildren> project_files;
    std::mutex project_files_mutex;
    ImFont *gui_font;
    ImFont *text_buffer_font;
    std::vector<std::shared_ptr<FileTextBuffer>> open_text_buffers;
    std::shared_ptr<FileTextBuffer> most_recent_text_buffer;
};

std::vector<DirectoryEntryWithChildren> iterate_directory_at_path(std::filesystem::path path);

uint32_t project_files_iteration_callback(void *state, SDL_TimerID timer_id, uint32_t interval);

std::string load_file_content(std::filesystem::path const &file_path);
std::string get_editor_content(TextEditor &editor);
void save_file_buffer_to_file(FileTextBuffer &buffer);

uint16_t get_target_fps();

} // namespace LADE

#endif // __CORE_H__
