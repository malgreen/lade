# TODO

- use MenuItemEx instead of MenuItem
- use BeginMenuEx insteado of BeginMenu
- implement New File and Open File
- implement custom shortcut system:
    Use SDL3 keycodes instead of ImGuiKey Shortcuts, which are scancodes.
    Necessary in order to support remapping. Use SDL_GetKeyDown?
- remember window size
- implement ctrl+backspace = delete word for editor
- add licenses for dependencies
- decide how to deal with opening/saving files... it could be smarter to have a constantly loaded stream of a file, and then write to it? or maybe just autosave...
- add Tracy profiler - opening some directories is very slow...
- set up a decent way to create custom LanguageDefinitions (for syntax highlighting)
    bascially, we just need to instantiate objects of type `TextEditor::LanguageDefinition`
- add terminal (see [ImGui Terminal](https://github.com/nealmick/ImGui-Terminal))
- add icons to file tree (use regex, i.e. \*.cpp or \*compose.yml)
- use modifiers to control scaling (?)

## Backlog

- separate into functions (init_sdl, init_imgui, exit)
- (maybe) use [SDL3 main callbacks](https://wiki.libsdl.org/SDL3/README-main-functions)
