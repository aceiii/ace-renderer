#include "application.hpp"

#include <iostream>
#include <argparse/argparse.hpp>
#include <magic_enum/magic_enum.hpp>
#include <spdlog/spdlog.h>
#include <SDL3/SDL.h>

#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>

using namespace app;

namespace {
  SDL_Texture *texture = nullptr;
  bool redraw = true;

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
        std::format_to(std::back_inserter(buffer), "0x{:X}", event_type);
        return buffer;
    }
  }

  auto FillWithNoise(SDL_Texture *texture) -> void {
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
}

Application::Application(app::Config config) : config_{std::move(config)}
{
}

bool Application::OnInitialize() {
  // texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, 600, 400);
  // if (!texture) {
  //   spdlog::error("Failed to create texture: {}", SDL_GetError());
  //   return false;
  // }

  return true;
}

void Application::OnUpdate(double delta_time) {
  // if (redraw) {
  //   FillWithNoise(texture);
  //   redraw = false;
  // }
}

void Application::OnRender() {
  static bool show_scene = true;
  if (ImGui::Begin("Scene", &show_scene)) {
    // ImGui::Image((ImTextureID)(intptr_t)texture, ImVec2((float)texture->w, (float)texture->h));
  }
  ImGui::End();
}

void Application::OnCleanup() {
  // SDL_DestroyTexture(texture);
}

void Application::OnResize() {
  redraw = true;
}

void Application::OnMouseMove(platform::MouseMoveEvent event) {
  redraw = true;
}
