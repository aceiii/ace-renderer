#include "sdl_application.hpp"

#include <iostream>
#include <argparse/argparse.hpp>
#include <magic_enum/magic_enum.hpp>
#include <spdlog/spdlog.h>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>


using namespace platform;

namespace {

  auto EventName(Uint32 event_type) -> std::string_view {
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
        buffer.clear();
        std::format_to(std::back_inserter(buffer), "0x{:X}", event_type);
        return buffer;
    }
  }

}

struct SDLApplication::Context {
  bool quit;
  SDL_Window* window;
  SDL_Renderer* renderer;
};

SDLApplication::SDLApplication() {
}

SDLApplication::~SDLApplication() {
}

int SDLApplication::Run() {
  if (!Initialize()) {
      Cleanup();
      return 1;
  }

  MainLoop();
  Cleanup();

  return 0;
}

SDL_Renderer* SDLApplication::GetRenderer() const {
  return context_->renderer;
}

void SDLApplication::BeginImguiFrame() {
  ImGui_ImplSDL3_NewFrame();
  ImGui_ImplSDLRenderer3_NewFrame();
  ImGui::NewFrame();
}

void SDLApplication::EndImguiFrame() {
  ImGui::Render();
  ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), context_->renderer);
}

void SDLApplication::Quit() {
  context_->quit = true;
}

bool SDLApplication::Initialize() {
  context_ = std::make_unique<SDLApplication::Context>();

  if (!SDL_Init(SDL_INIT_VIDEO)) {
    spdlog::error("Failed to initialize SDL: {}", SDL_GetError());
    return false;
  }

  context_->window = SDL_CreateWindow("Toy UI", 1200, 800, SDL_WINDOW_RESIZABLE);
  if (!context_->window) {
    spdlog::error("Failed to create window: {}", SDL_GetError());
    return false;
  }

  SDL_RaiseWindow(context_->window);

  context_->renderer = SDL_CreateRenderer(context_->window, nullptr);
  if (!context_->renderer) {
    spdlog::error("Failed to create renderer: {}", SDL_GetError());
    return false;
  }

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();

  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
  io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;

  ImGui_ImplSDL3_InitForSDLRenderer(context_->window, context_->renderer);
  ImGui_ImplSDLRenderer3_Init(context_->renderer);

  return OnInitialize();
}

void SDLApplication::MainLoop() {
  Uint64 last_time = SDL_GetTicksNS();
  context_->quit = false;

  while (!context_->quit) {
    Uint64 current_time = SDL_GetTicksNS();
    double delta_time = (current_time - last_time) / 1000000000.0;
    last_time = current_time;

    Update(delta_time);

    Render();
  }
}

void SDLApplication::Update(double delta_time) {
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    ImGui_ImplSDL3_ProcessEvent(&event);
    switch (event.type) {
      case SDL_EVENT_QUIT: context_->quit = true; break;
      case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
        if (SDL_Window *window_to_destroy = SDL_GetWindowFromID(event.window.windowID); window_to_destroy == context_->window) {
          context_->quit = true;
        }
        break;
      }
      case SDL_EVENT_WINDOW_RESIZED:
        OnResize();
        break;
      case SDL_EVENT_MOUSE_MOTION:
        OnMouseMove(MouseMoveEvent{
          .x = event.motion.x,
          .y = event.motion.y,
          .dx = event.motion.xrel,
          .dy = event.motion.xrel,
        });
        break;
      case SDL_EVENT_KEY_UP:
        if (event.key.key == SDLK_S && event.key.mod & SDL_KMOD_GUI) {
          SDL_ShowSaveFileDialog([] (void* userdata, const char* const *fileList, int filter) {
            auto current = fileList;
            auto file = *current;
            while (file) {
              spdlog::info("Selected files: {}", *current);
              current++;
              file = *current;
            }
          }, static_cast<void*>(context_->window), context_->window, nullptr, 0, nullptr);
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
          }, static_cast<void*>(context_->window), context_->window, nullptr, 0, nullptr, true);
        }
        break;
      default:
        spdlog::info("Unhandled event: {}", EventName(event.type));
        break;
    }
  }

  OnUpdate(delta_time);
}

void SDLApplication::Render() {
  SDL_SetRenderDrawColor(context_->renderer, 30, 30, 30, 255);
  SDL_RenderClear(context_->renderer);

  OnRender();

  SDL_RenderPresent(context_->renderer);
}

void SDLApplication::Cleanup() {
  OnCleanup();

  ImGui_ImplSDLRenderer3_Shutdown();
  ImGui_ImplSDL3_Shutdown();
  ImGui::DestroyContext();

  SDL_DestroyRenderer(context_->renderer);
  SDL_DestroyWindow(context_->window);
  SDL_Quit();
}
