#include "core.h"
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace std;
namespace fs = filesystem;

namespace LADE {

void save_editor_content_to_file(TextEditor &editor, std::filesystem::directory_entry &file) {
    auto file_stream = std::ofstream(file.path(), std::ofstream::trunc);
    if (!file_stream.good()) {
        std::cerr << "broken file stream" << std::endl;
        return;
    }

    file_stream << editor.GetText();
    file_stream.close();
}

uint16_t get_target_fps() {
    // TODO: get refresh rate of monitor
    return 240;
}

} // namespace LADE
