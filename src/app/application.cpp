#include "application.hpp"

#include <expected>
#include <iostream>
#include <argparse/argparse.hpp>
#include <magic_enum/magic_enum.hpp>
#include <spdlog/spdlog.h>
#include <SDL3/SDL.h>
#include <imgui.h>


using namespace app;

struct SDLTextureDeleter {
  void operator()(SDL_Texture* texture) const {
    SDL_DestroyTexture(texture);
  }
};

using Texture = std::unique_ptr<SDL_Texture, SDLTextureDeleter>;

namespace {
  Texture bg_texture = nullptr;
  Texture texture = nullptr;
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

  auto FillWithNoise(SDL_Texture& texture) -> void {
    void *raw_pixels;
    int pitch;
    if (SDL_LockTexture(&texture, nullptr, &raw_pixels, &pitch)) {
      auto pixels = static_cast<uint32_t*>(raw_pixels);
      int stride = pitch / sizeof(uint32_t);

      for (int y = 0; y < texture.h; y++) {
        for (int x = 0; x < texture.w; x++) {
          const uint8_t val = SDL_rand(256);
          pixels[(y * stride) + x] = (val << 24) | (val << 16) | (val << 8) | 255;
        }
      }

      SDL_UnlockTexture(&texture);
    }
  };

  auto CreateTexture(SDL_Renderer* renderer, SDL_PixelFormat pixel_format, SDL_TextureAccess texture_access, int width, int height) -> std::expected<Texture, std::string> {
    SDL_Texture* texture = SDL_CreateTexture(renderer, pixel_format, texture_access, width, height);
    if (!texture) {
      return std::unexpected{std::format("Failed to create texture: {}", SDL_GetError())};
    }
    return Texture{texture};
  }
}

Application::Application(app::Config config) : config_{std::move(config)}
{
}

bool Application::OnInitialize() {
  if (auto res = CreateTexture(GetRenderer(), SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, 16, 16); !res) {
    spdlog::error("bg_texture: {}", res.error());
    return false;
  } else {
    bg_texture = std::move(*res);
  }

  if (auto res = CreateTexture(GetRenderer(), SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, 128, 128); !res) {
    spdlog::error("texture: {}", res.error());
    return false;
  } else {
    texture = std::move(*res);
  }

  SDL_SetRenderTarget(GetRenderer(), bg_texture.get());
  SDL_SetRenderDrawColor(GetRenderer(), 21, 23, 24, 255);
  SDL_RenderClear(GetRenderer());
  SDL_SetRenderDrawColor(GetRenderer(), 51, 53, 54, 128);
  SDL_RenderLine(GetRenderer(), 0.5f, 0.5f, 0.5f, 15.5f);
  SDL_RenderLine(GetRenderer(), 0.5f, 0.5f, 15.5f, 0.5f);
  SDL_SetRenderTarget(GetRenderer(), nullptr);

  return true;
}

void Application::OnUpdate(double delta_time) {
  if (redraw) {
    FillWithNoise(*texture);
    redraw = false;
  }
}

void Application::OnRender() {
  SDL_RenderTextureTiled(GetRenderer(), bg_texture.get(), nullptr, 1.0, nullptr);

  BeginImguiFrame();
  {
    static bool show_scene = true;
    if (ImGui::Begin("Scene", &show_scene)) {
      ImDrawList* draw_list = ImGui::GetWindowDrawList();
      draw_list->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest);
      ImGui::Image((ImTextureID)(intptr_t)texture.get(), ImVec2(texture->w * 4.0f, texture->h * 4.0f));
    }
    ImGui::End();
  }
  EndImguiFrame();
}

void Application::OnCleanup() {
  bg_texture = nullptr;
  texture = nullptr;
}

void Application::OnResize() {
  redraw = true;
}

void Application::OnMouseMove(platform::MouseMoveEvent event) {
  redraw = true;
}
