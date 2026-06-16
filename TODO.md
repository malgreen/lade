# TODO

- show if a file is not saved?
- implement font scaling for editor
- use MenuItemEx instead of MenuItem
- use BeginMenuEx insteado of BeginMenu
- implement New File and Open File
- remember window size
- implement ctrl+backspace = delete word for editor
- add licenses for dependencies
- decide how to deal with opening/saving files... it could be smarter to have a constantly loaded stream of a file, and then write to it? or maybe just autosave...
- add Tracy profiler - opening some directories is very slow...
- set up a decent way to create custom LanguageDefinitions (for syntax highlighting)

    bascially, we just need to instantiate objects of type `TextEditor::LanguageDefinition`
- use modifiers to control scaling
- add terminal (see [ImGui Terminal](https://github.com/nealmick/ImGui-Terminal))
- add icons to file tree (use regex, i.e. \*.cpp or \*compose.yml)

## Backlog

- separate into functions (init_sdl, init_imgui, exit)
- (maybe) use [SDL3 main callbacks](https://wiki.libsdl.org/SDL3/README-main-functions)
- (maybe) don't iterate directories every frame (cache in state? this was previously done)

