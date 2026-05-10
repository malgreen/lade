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
    if (!SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED)) {
        std::cerr << "SDL_SetWindowPosition error: " << SDL_GetError() << std::endl;
        return 3;
    }
    if (!SDL_ShowWindow(window)) {
        std::cerr << "SDL_ShowWindow error: " << SDL_GetError() << std::endl;
        return 4;
    }

    SDL_GPUDevice *gpu_device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL | SDL_GPU_SHADERFORMAT_METALLIB, true, nullptr);
    if (gpu_device == nullptr) {
        std::cerr << "SDL_CreateGPUDevice error: " << SDL_GetError() << std::endl;
        return 5;
    }

    if (!SDL_ClaimWindowForGPUDevice(gpu_device, window)) {
        std::cerr << "SDL_ClaimWindowForGPUDevice error: " << SDL_GetError() << std::endl;
        return 6;
    }
    if (!SDL_SetGPUSwapchainParameters(gpu_device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_MAILBOX)) {
        std::cerr << "SDL_SetGPUSwapchainParameters error: " << SDL_GetError() << std::endl;
        return 7;
    } // TODO: is it the best presentmode for a GUI application?


    // === main loop === //
    bool quit = false;
    SDL_Event event;

    while (!quit) {
        // === events === //
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    quit = true;
                    break;
            }
        }

        if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) {
            SDL_Delay(10); // 10ms
            continue;
        }

        // === update === //



        // === render === //
        SDL_GPUCommandBuffer *gpu_command_buffer = SDL_AcquireGPUCommandBuffer(gpu_device);
        if (gpu_command_buffer == nullptr) {
            std::cerr << "SDL_AcquireGPUCommandBuffer error: " << SDL_GetError() << std::endl;
            return 8;
        }

        SDL_GPUTexture *gpu_swapchain_texture;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(gpu_command_buffer, window, &gpu_swapchain_texture, nullptr, nullptr)) {
            std::cerr << "SDL_WaitAndAcquireGPUSwapchainTexture error: " << SDL_GetError() << std::endl;
            return 9;
        }


        if (!SDL_SubmitGPUCommandBuffer(gpu_command_buffer)) {
            std::cerr << "SDL_SubmitGPUCommandBuffer error: " << SDL_GetError() << std::endl;
            return 10;
        }
    }


    // === cleanup === //
    SDL_DestroyWindow(window);
    SDL_Quit();
}
