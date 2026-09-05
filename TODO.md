# TODO

- implement Open Folder <DOING>

    project path should be optional.
    if there is not project path, don't show file tree.
    Open Folder should just set the project path.
    *STATUS*: project path is now optional, now the action should be implemented

- add icons to file tree (use regex, i.e. \*.cpp or \*compose.yml, or just a simple C++ string `ends_with`)

- use a fork of ImGuiColorTextEdit

    possibly: [this one](https://github.com/goossens/ImGuiColorTextEdit)
    also has LSP example?

- implement renaming files and folders

- remember window size

- implement ctrl+backspace = delete word for editor

- add licenses for dependencies

- decide how to deal with opening/saving files... it could be smarter to have a constantly loaded stream of a file, and then write to it? or maybe just autosave...

- add Tracy profiler

- set up a decent way to create custom LanguageDefinitions (for syntax highlighting)
    bascially, we just need to instantiate objects of type `TextEditor::LanguageDefinition`

- add terminal (see [ImGui Terminal](https://github.com/nealmick/ImGui-Terminal))

- use modifiers to control scaling (?)

## Backlog

- separate into functions (init_sdl, init_imgui, exit)

- (maybe) use [SDL3 main callbacks](https://wiki.libsdl.org/SDL3/README-main-functions)
