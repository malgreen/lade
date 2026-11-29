# TODO

Tasks are just `##` sections... removed when finished.

## State Serialization

use folders in appdata
remember key points of state (open windows, window size, etc.)
save imgui.ini and state for each specific project
state should be different for each project
there should be a nullproject used when project is nullopt so open tabs are remembered between sessions


## File Tree Icons

add icons to file tree
i.e. \*.cpp or \*compose.yml
maybe just C++ `ends_with`


## File/Directory renaming

rename stuf


## don't use ImGuiColorTextEdit keyboard bindings

instead, set up custom bindings with the action map
"Ctrl -" also crashes right now due to `Function::toggleComments`


# Backlog

- implement ctrl+backspace = delete word for editor

- decide how to deal with opening/saving files... it could be smarter to have a constantly loaded stream of a file, and then write to it? or maybe just autosave...

- add Tracy profiler

- set up a decent way to create custom LanguageDefinitions (for syntax highlighting)
    bascially, we just need to instantiate objects of type `TextEditor::LanguageDefinition`
    maybe use YML

- add terminal (see [ImGui Terminal](https://github.com/nealmick/ImGui-Terminal))

- use modifiers to control scaling (?)

- separate into functions (init_sdl, init_imgui, exit)

- (maybe) use [SDL3 main callbacks](https://wiki.libsdl.org/SDL3/README-main-functions)

- embed font resource in executable (e.g. with CMake Resource Compiler - see [this](https://caiorss.github.io/C-Cpp-Notes/resources-executable.html))
