#include "SDL3/SDL_events.h"
#include "SDL3/SDL_filesystem.h"
#include "SDL3/SDL_gpu.h"
#include "SDL3/SDL_keycode.h"
#include "SDL3/SDL_timer.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>
#include <iostream>

#include "core.h"
#include "gui.h"

const auto SWAPCHAIN_COMPOSITION = SDL_GPU_SWAPCHAINCOMPOSITION_SDR;
// TODO: supported presentmode differs by platform
//       ideal setup:
//          Linux:   VSYNC
//          macOS:   VSYNC
//          Windows: Immediate
const auto PRESENT_MODE = SDL_GPU_PRESENTMODE_VSYNC;

int main(int argc, char *argv[]) {
    // === init === //
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init error: " << SDL_GetError() << std::endl;
        return 1;
    }

    // TODO: remember dimensions between launches. maybe at first launch, just launch fullscreen?
    auto window_width = static_cast<int>(1280);
    auto window_height = static_cast<int>(720);

    auto *window = SDL_CreateWindow("LADE", window_width, window_height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (window == nullptr) {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << std::endl;
        return 1;
    }
    if (!SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED)) {
        std::cerr << "SDL_SetWindowPosition error: " << SDL_GetError() << std::endl;
        return 1;
    }
    if (!SDL_ShowWindow(window)) {
        std::cerr << "SDL_ShowWindow error: " << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_GPUDevice *gpu_device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL | SDL_GPU_SHADERFORMAT_METALLIB, true, nullptr);
    if (gpu_device == nullptr) {
        std::cerr << "SDL_CreateGPUDevice error: " << SDL_GetError() << std::endl;
        return 1;
    }

    if (!SDL_ClaimWindowForGPUDevice(gpu_device, window)) {
        std::cerr << "SDL_ClaimWindowForGPUDevice error: " << SDL_GetError() << std::endl;
        return 1;
    }
    if (!SDL_SetGPUSwapchainParameters(gpu_device, window, SWAPCHAIN_COMPOSITION, PRESENT_MODE)) {
        std::cerr << "SDL_SetGPUSwapchainParameters error: " << SDL_GetError() << std::endl;
        return 1;
    } // TODO: is it the best presentmode for a GUI application? either VSync or Mailbox + Framerate cap

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    auto *gui_font = io.Fonts->AddFontFromFileTTF((std::string(SDL_GetBasePath()) += "ArimoNerdFont-Regular.ttf").c_str(), 16.0f);
    auto *buffer_font = io.Fonts->AddFontFromFileTTF((std::string(SDL_GetBasePath()) += "IosevkaNerdFont-Regular.ttf").c_str(), 16.0f);

    ImGui_ImplSDL3_InitForSDLGPU(window);
    ImGui_ImplSDLGPU3_InitInfo init_info{
        .Device = gpu_device,
        .ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(gpu_device, window),
        .MSAASamples = SDL_GPU_SAMPLECOUNT_1,
        .SwapchainComposition = SWAPCHAIN_COMPOSITION,
        .PresentMode = PRESENT_MODE,
    };
    ImGui_ImplSDLGPU3_Init(&init_info);

    // === main loop === //

    LADE::State state{
        .main_window = window,
        .gui_font = gui_font,
        .text_buffer_font = buffer_font,
        .unscaled_style = {},
        .open_text_buffers = {},
        .most_recent_text_buffer = nullptr,
        .action_map = LADE::get_default_action_map(),
        .action_shortcuts = LADE::get_default_action_shortcuts(),
        
    }; 

    //TODO: only for debug purposes...
    //      otherwise check for CLI arguments (i.e. .. or  ~/Projects/lade)?
    //      probably also need to make it fork at some point     
    LADE::change_project(&state, std::filesystem::current_path());

    // TODO: temporary. settings should contain style.
    if (SDL_GetSystemTheme() == SDL_SYSTEM_THEME_LIGHT) {
        ImGui::StyleColorsLight(&state.unscaled_style);
    } else {
        ImGui::StyleColorsDark(&state.unscaled_style);
    }

    LADE::apply_style_and_scaling(window, state.unscaled_style);

    auto target_fps = LADE::get_target_fps(window);
    uint64_t ticks = 0, dt = 0;
    bool first_frame = true;

    std::set<SDL_Keycode> pressed_keys;

    SDL_Event event;
    bool quit = false;

    while (!quit) {
        ticks = SDL_GetTicksNS();

        // === events === //
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            switch (event.type) {
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP: {

                // below is necessary according to https://github.com/ocornut/imgui/blob/master/examples/example_sdl3_sdlgpu3/main.cpp
                // idk if it is, though...
                // if (io.WantCaptureKeyboard) {
                //     break;
                // }

                auto key = event.key.key;

                // TODO: just to support macOS we treat left command as left control...
                //      maybe come up with a better approach?
                if (key == SDLK_LGUI) {
                    key = SDLK_LCTRL;
                }

                if (event.type == SDL_EVENT_KEY_DOWN) {
                    pressed_keys.insert(key);
                } else {
                    pressed_keys.erase(key);
                }

                if (state.action_shortcuts.contains(pressed_keys)) {
                    auto action = state.action_shortcuts.at(pressed_keys);
                    state.action_map.at(action) = true;
                }
                break;
            }
            case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
                target_fps = LADE::get_target_fps(window); // TODO should also be done if display refresh rate
                LADE::apply_style_and_scaling(window, state.unscaled_style);
                break;
            case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
                LADE::apply_style_and_scaling(window, state.unscaled_style);
                break;
            case SDL_EVENT_SYSTEM_THEME_CHANGED:
                if (SDL_GetSystemTheme() == SDL_SYSTEM_THEME_LIGHT) {
                    ImGui::StyleColorsLight(&state.unscaled_style);
                } else {
                    ImGui::StyleColorsDark(&state.unscaled_style);
                }
                for (auto &buf : state.open_text_buffers) {
                    buf.editor.SetPalette(SDL_GetSystemTheme() == SDL_SYSTEM_THEME_LIGHT ? TextEditor::GetLightPalette() : TextEditor::GetDarkPalette());
                }
                LADE::apply_style_and_scaling(window, state.unscaled_style);
                break;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                quit = event.window.windowID == SDL_GetWindowID(window);
                break;
            case SDL_EVENT_QUIT:
                quit = true;
                break;
            default:
                std::cout << "WARN: Unhandled event: " << event.type << std::endl;
                break;
            }
        }

        if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) {
            SDL_Delay(10); // 10ms
            continue;
        }

        // === update === //
        ImGui_ImplSDLGPU3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        if (first_frame) {
            LADE::layout();
            first_frame = false;
        }
        LADE::gui(&state);

        // === render === //
        ImGui::Render();
        ImDrawData *draw_data = ImGui::GetDrawData();
        const bool minimized = draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f;

        SDL_GPUCommandBuffer *gpu_command_buffer = SDL_AcquireGPUCommandBuffer(gpu_device);
        if (gpu_command_buffer == nullptr) {
            std::cerr << "SDL_AcquireGPUCommandBuffer error: " << SDL_GetError() << std::endl;
            return 1;
        }

        SDL_GPUTexture *gpu_swapchain_texture = nullptr;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(gpu_command_buffer, window, &gpu_swapchain_texture, nullptr, nullptr)) {
            std::cerr << "SDL_WaitAndAcquireGPUSwapchainTexture error: " << SDL_GetError() << std::endl;
            return 1;
        }

        if (gpu_swapchain_texture && !minimized) {
            ImGui_ImplSDLGPU3_PrepareDrawData(draw_data, gpu_command_buffer);
            SDL_GPUColorTargetInfo target_info{
                .texture = gpu_swapchain_texture,
                .mip_level = 0,
                .layer_or_depth_plane = 0,
                .clear_color = SDL_FColor{.r = 0.39f, .g = 0.58f, .b = 0.93f, .a = 1.00f},
                .load_op = SDL_GPU_LOADOP_CLEAR,
                .store_op = SDL_GPU_STOREOP_STORE,
                .cycle = false,
            };
            SDL_GPURenderPass *render_pass = SDL_BeginGPURenderPass(gpu_command_buffer, &target_info, 1, nullptr);
            ImGui_ImplSDLGPU3_RenderDrawData(draw_data, gpu_command_buffer, render_pass);
            SDL_EndGPURenderPass(render_pass);
        }

        if (!SDL_SubmitGPUCommandBuffer(gpu_command_buffer)) {
            std::cerr << "SDL_SubmitGPUCommandBuffer error: " << SDL_GetError() << std::endl;
            return 1;
        }

        dt = SDL_GetTicksNS() - ticks;
        SDL_DelayPrecise(1'000'000'000 / target_fps - dt);
    }

    // === cleanup === //
    if (state.project) {
        SDL_RemoveTimer(state.project->project_files_iteration_timer);
    }

    SDL_WaitForGPUIdle(gpu_device);
    ImGui_ImplSDL3_Shutdown();
    ImGui_ImplSDLGPU3_Shutdown();
    ImGui::DestroyContext();

    SDL_ReleaseWindowFromGPUDevice(gpu_device, window);
    SDL_DestroyGPUDevice(gpu_device);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
