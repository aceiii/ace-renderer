#include "application.hpp"
#include "app/texture.hpp"
#include "app/texture_renderer.hpp"

#include <expected>
#include <iostream>
#include <argparse/argparse.hpp>
#include <magic_enum/magic_enum.hpp>
#include <spdlog/spdlog.h>
#include <SDL3/SDL.h>
#include <imgui.h>


using namespace app;

namespace {
  Texture bg_texture = nullptr;
  std::unique_ptr<TextureRenderer> texture_renderer;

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

  auto FillWithNoise(TextureRenderer& texture_renderer) -> void {
    texture_renderer.BeginDrawing([](TextureRenderer& renderer, int width, int height) {
      for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
          const uint8_t val = SDL_rand(256);
          renderer.Plot(x, y, val, val, val, 255);
        }
      }
    });
  }

  auto Line(TextureRenderer& texture_renderer, int ax, int ay, int bx, int by, uint8_t r, uint8_t g, uint8_t b, uint8_t a) -> void {
    // for (float t = 0.0f; t < 1.0f; t += 0.02f) {
    //   int x = std::round(ax + (bx - ax) * t);
    //   int y = std::round(ay + (by - ay) * t);
    //   texture_renderer.Plot(x, y, r, g, b, a);
    // }

    if (ax > bx) {
      std::swap(ax, by);
      std::swap(ay, by);
    }

    for (int x = ax; x <= bx; ++x) {
      float t = (x - ax) / static_cast<float>(bx - ax);
      int y = std::round(ay + (by - ay) * t);
      texture_renderer.Plot(x, y, r, g, b, a);
    }
  }

  auto DrawTriangle(TextureRenderer& texture_renderer) -> void {
    texture_renderer.BeginDrawing([](TextureRenderer& renderer, int width, int height) {
      int ax =  7, ay =  3;
      int bx = 12, by = 37;
      int cx = 62, cy = 53;

      renderer.Fill(0, 0, 0, 255);

      Line(renderer, ax, ay, bx, by, 64, 128, 255, 255);
      Line(renderer, cx, cy, bx, by, 0, 255, 0, 255);
      Line(renderer, cx, cy, ax, ay, 255, 200, 0, 255);
      Line(renderer, ax, ay, cx, cy, 255, 0, 0, 255);

      renderer.Plot(ax, ay, 255, 255, 255, 255);
      renderer.Plot(bx, by, 255, 255, 255, 255);
      renderer.Plot(cx, cy, 255, 255, 255, 255);
    });
  }
}

Application::Application(app::Config config) : config_{std::move(config)}
{
}

bool Application::OnInitialize() {
  if (auto res = CreateRenderTarget(GetRenderer(), 16, 16); !res) {
    spdlog::error("bg_texture: {}", res.error());
    return false;
  } else {
    bg_texture = std::move(*res);
  }

  if (auto res = CreateTexture(GetRenderer(), 64, 64); !res) {
    spdlog::error("texture: {}", res.error());
    return false;
  } else {
    texture_renderer = std::make_unique<TextureRenderer>(std::move(*res), TextureRenderer::Config{
      .flip_y = true,
    });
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
    // FillWithNoise(*texture_renderer);
    DrawTriangle(*texture_renderer);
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
      ImGui::Image((ImTextureID)(intptr_t)texture_renderer->GetTexture(), ImVec2(texture_renderer->GetWidth() * 4.0f, texture_renderer->GetHeight() * 4.0f));
    }
    ImGui::End();
  }
  EndImguiFrame();
}

void Application::OnCleanup() {
  bg_texture = nullptr;
  texture_renderer = nullptr;
}

void Application::OnResize() {
  redraw = true;
}

void Application::OnMouseMove(platform::MouseMoveEvent event) {
  redraw = true;
}
