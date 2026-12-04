#include "application.hpp"
#include "app_config_policy.hpp"
#include "config_parser.hpp"

#include <iostream>
#include <argparse/argparse.hpp>
#include <magic_enum/magic_enum.hpp>
#include <spdlog/spdlog.h>
#include <SDL3/SDL.h>

#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>


namespace {

  bool SetLoggingLevel(const std::string &level_name) {
    auto level = magic_enum::enum_cast<spdlog::level>(level_name);
    if (level.has_value()) {
      spdlog::set_level(level.value());
      return true;
    }
    return false;
  }

  auto Run() -> int {
    auto eventName = [](Uint32 event_type) -> std::string_view {
      static std::string buffer;
      switch (event_type) {
        case SDL_EVENT_QUIT: return "SDL_EVENT_QUIT";
        case SDL_EVENT_WINDOW_SHOWN: return "SDL_EVENT_WINDOW_SHOWN";
        case SDL_EVENT_WINDOW_HIDDEN: return "SDL_EVENT_WINDOW_HIDDEN";
        case SDL_EVENT_WINDOW_EXPOSED: return "SDL_EVENT_WINDOW_EXPOSED";
        case SDL_EVENT_WINDOW_MOVED: return "SDL_EVENT_WINDOW_MOVED";
        case SDL_EVENT_WINDOW_RESIZED: return "SDL_EVENT_WINDOW_RESIZED";
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: return "SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED";
        case SDL_EVENT_WINDOW_METAL_VIEW_RESIZED: return "SDL_EVENT_WINDOW_METAL_VIEW_RESIZED";
        case SDL_EVENT_WINDOW_MINIMIZED: return "SDL_EVENT_WINDOW_MINIMIZED";
        case SDL_EVENT_WINDOW_MAXIMIZED: return "SDL_EVENT_WINDOW_MAXIMIZED";
        case SDL_EVENT_WINDOW_RESTORED: return "SDL_EVENT_WINDOW_RESTORED";
        case SDL_EVENT_WINDOW_MOUSE_ENTER: return "SDL_EVENT_WINDOW_MOUSE_ENTER";
        case SDL_EVENT_WINDOW_MOUSE_LEAVE: return "SDL_EVENT_WINDOW_MOUSE_LEAVE";
        case SDL_EVENT_WINDOW_FOCUS_GAINED: return "SDL_EVENT_WINDOW_FOCUS_GAINED";
        case SDL_EVENT_WINDOW_FOCUS_LOST: return "SDL_EVENT_WINDOW_FOCUS_LOST";
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: return "SDL_EVENT_WINDOW_CLOSE_REQUESTED";
        case SDL_EVENT_WINDOW_HIT_TEST: return "SDL_EVENT_WINDOW_HIT_TEST";
        case SDL_EVENT_WINDOW_ICCPROF_CHANGED: return "SDL_EVENT_WINDOW_ICCPROF_CHANGED";
        case SDL_EVENT_WINDOW_DISPLAY_CHANGED: return "SDL_EVENT_WINDOW_DISPLAY_CHANGED";
        case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED: return "SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED";
        case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED: return "SDL_EVENT_WINDOW_SAFE_AREA_CHANGED";
        case SDL_EVENT_WINDOW_OCCLUDED: return "SDL_EVENT_WINDOW_OCCLUDED";
        case SDL_EVENT_WINDOW_ENTER_FULLSCREEN: return "SDL_EVENT_WINDOW_ENTER_FULLSCREEN";
        case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN: return "SDL_EVENT_WINDOW_LEAVE_FULLSCREEN";
        case SDL_EVENT_WINDOW_DESTROYED: return "SDL_EVENT_WINDOW_DESTROYED";
        default:
          std::format_to(std::back_inserter(buffer), "0x{:X}", event_type);
          return buffer;
      }
    };

    auto fillWithNoise = [](SDL_Texture *texture) -> void {
      void *raw_pixels;
      int pitch;
      if (SDL_LockTexture(texture, nullptr, &raw_pixels, &pitch)) {
        auto pixels = static_cast<uint32_t*>(raw_pixels);
        int stride = pitch / sizeof(uint32_t);

        for (int y = 0; y < texture->h; y++) {
          for (int x = 0; x < texture->w; x++) {
            const uint8_t val = SDL_rand(256);
            // SDL_WriteSurfacePixel(surface, x, y, val, val, val, 255);
            pixels[(y * stride) + x] = (val << 24) | (val << 16) | (val << 8) | 255;
          }
        }

        SDL_UnlockTexture(texture);
      }
    };

    if (!SDL_Init(SDL_INIT_VIDEO)) {
      spdlog::error("Failed to initialize SDL: {}", SDL_GetError());
      return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Toy UI", 600, 400, SDL_WINDOW_RESIZABLE);
    if (!window) {
      spdlog::error("Failed to create window: {}", SDL_GetError());
      return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
      spdlog::error("Failed to create renderer: {}", SDL_GetError());
      return 1;
    }

    SDL_Texture *texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, 600, 400);
    if (!texture) {
      spdlog::error("Failed to create texture: {}", SDL_GetError());
      return 1;
    }

    SDL_Event event;
    bool quit = false;
    bool redraw = true;

    std::vector<SDL_Window*> child_windows;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;

    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    while (!quit) {
      while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL3_ProcessEvent(&event);
        switch (event.type) {
          case SDL_EVENT_QUIT: quit = true; break;
          case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
            if (SDL_Window *window_to_destroy = SDL_GetWindowFromID(event.window.windowID); window_to_destroy == window) {
              quit = true;
            } else {
              std::erase(child_windows, window_to_destroy);
              SDL_DestroyWindow(window_to_destroy);
            }
            break;
          }
          case SDL_EVENT_WINDOW_RESIZED:
            // SDL_DestroySurface(surface);
            // surface = SDL_GetWindowSurface(window);
            redraw = true;
            break;
          case SDL_EVENT_MOUSE_MOTION: redraw = true; break;
          case SDL_EVENT_KEY_UP:
            if (event.key.key == SDLK_N && event.key.mod & SDL_KMOD_GUI) {
              if (SDL_Window *new_window = SDL_CreatePopupWindow(window, 150, 150, 300, 300, SDL_WINDOW_TOOLTIP); !new_window) {
                spdlog::error("Failed to create child window: {}", SDL_GetError());
              } else {
                child_windows.push_back(new_window);
              }
            }
            else if (event.key.key == SDLK_S && event.key.mod & SDL_KMOD_GUI) {
              SDL_ShowSaveFileDialog([] (void* userdata, const char* const *fileList, int filter) {
                auto current = fileList;
                auto file = *current;
                while (file) {
                  spdlog::info("Selected files: {}", *current);
                  current++;
                  file = *current;
                }
              }, static_cast<void*>(window), window, nullptr, 0, nullptr);
            }
            else if (event.key.key == SDLK_O && event.key.mod & SDL_KMOD_GUI) {
              SDL_ShowOpenFileDialog([] (void* userdata, const char* const *fileList, int filter) {
                auto current = fileList;
                auto file = *current;
                while (file) {
                  spdlog::info("Selected files: {}", *current);
                  current++;
                  file = *current;
                }
              }, static_cast<void*>(window), window, nullptr, 0, nullptr, true);
            }
            break;
          default:
            spdlog::info("Unhandled event: {}", eventName(event.type));
            break;
        }
      }

      if (redraw) {
        // update
        fillWithNoise(texture);
        redraw = false;
      }

      ImGui_ImplSDL3_NewFrame();
      ImGui_ImplSDLRenderer3_NewFrame();
      ImGui::NewFrame();
      ImGui::ShowDemoWindow();
      ImGui::Render();

      SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
      SDL_RenderClear(renderer);
      SDL_RenderTexture(renderer, texture, nullptr, nullptr);
      ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
      SDL_RenderPresent(renderer);
    }

    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    for (auto child_window: child_windows) {
      SDL_DestroyWindow(child_window);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
  }

}

int Application::Run(int argc, char* argv[]) {
  auto config = ConfigParser<AppConfigPolicy>::Parse(argc, argv);
  if (!config) {
    std::cerr << config.error();
    return EXIT_FAILURE;
  }

  SetLoggingLevel(config->log_level);

  int result = ::Run();

  spdlog::info("Exiting.");

  return result;
}
