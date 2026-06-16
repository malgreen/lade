#ifndef __CORE_H__
#define __CORE_H__

#include "imgui.h"
#include <TextEditor.h>
#include <cstdint>
#include <filesystem>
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
};

struct State {
    std::string project_name;
    std::filesystem::path project_path;
    ImFont *gui_font;
    ImFont *text_buffer_font;
    std::vector<FileTextBuffer *> open_text_buffers;
    FileTextBuffer *most_recent_text_buffer;
};

void save_editor_content_to_file(TextEditor &editor, std::filesystem::directory_entry &file);

uint16_t get_target_fps();

} // namespace LADE

#endif // __CORE_H__
