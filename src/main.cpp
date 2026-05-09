#include <iostream>
#include <SDL3/SDL.h>


int main(int argc, char* argv[]) {
    // === init === //
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init error: " << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("LADE", 1280, 720, SDL_WINDOW_RESIZABLE);
    if (window == nullptr) {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << std::endl;
        return 2;
    }


    // === main loop === //
    bool quit = false;
    SDL_Event event;

    while (!quit) {
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    quit = true;
                    break;
            }
        }
    }


    // === cleanup === //
    SDL_DestroyWindow(window);
    SDL_Quit();
}
