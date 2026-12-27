#include "application.hpp"
#include "app/timer.hpp"
#include "app/texture.hpp"
#include "app/texture_renderer.hpp"
#include "app/obj_loader.hpp"

#include <expected>
#include <iostream>
#include <thread>
#include <atomic>
#include <argparse/argparse.hpp>
#include <magic_enum/magic_enum.hpp>
#include <spdlog/spdlog.h>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_internal.h>


using namespace app;

namespace {
  bool show_demo_window = false;
  bool show_lines_window = true;
  bool show_wireframe_window = true;
  bool show_triangles_window = true;

  Texture bg_texture = nullptr;
  std::unique_ptr<TextureRenderer> texture_renderer{};

  std::array<double, 10> fps_queue;
  int fps_idx = 0;
  float fps = 0.0f;

  int num_lines = 2<<20;
  bool redraw = true;
  std::atomic<double> draw_time = 0.0;
  std::atomic<bool> drawing = false;
  std::atomic<bool> drawing_done = false;
  std::jthread draw_thread{};

  Model model;
  std::unique_ptr<TextureRenderer> wireframe_renderer{};
  bool redraw_wireframe = false;

  std::unique_ptr<TextureRenderer> triangles_renderer{};
  bool redraw_triangles = false;
  std::atomic<double> triangles_draw_time = 0.0;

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

  auto FillWithNoise(TextureRenderer& renderer) -> void {
    for (int y = 0; y < renderer.GetHeight(); y++) {
      for (int x = 0; x < renderer.GetWidth(); x++) {
        const uint8_t val = SDL_rand(256);
        renderer.Plot(x, y, val, val, val, 255);
      }
    }
  }

  auto Line(TextureRenderer& renderer, int ax, int ay, int bx, int by, uint8_t r, uint8_t g, uint8_t b, uint8_t a) -> void {
    // // NOTE: first attempt
    // for (float t = 0.0f; t < 1.0f; t += 0.02f) {
    //   int x = std::round(ax + (bx - ax) * t);
    //   int y = std::round(ay + (by - ay) * t);
    //   renderer.Plot(x, y, r, g, b, a);
    // }

    // // NOTE: second attempt
    // if (ax > bx) {
    //   std::swap(ax, bx);
    //   std::swap(ay, by);
    // }
    // for (int x = ax; x <= bx; ++x) {
    //   float t = (x - ax) / static_cast<float>(bx - ax);
    //   int y = std::round(ay + (by - ay) * t);
    //   renderer.Plot(x, y, r, g, b, a);
    // }

    // NOTE: third attempt
    bool steep = std::abs(ax - bx) < std::abs(ay - by);
    if (steep) {
      std::swap(ax, ay);
      std::swap(bx, by);
    }
    if (ax > bx) {
      std::swap(ax, bx);
      std::swap(ay, by);
    }
    int y = ay;
    int error = 0;
    for (int x = ax; x <= bx; ++x) {
      if (steep) {
        renderer.Plot(y, x, r, g, b, a);
      } else {
        renderer.Plot(x, y, r, g, b, a);
      }
      error += 2 * std::abs(by - ay);
      if (error > bx - ax) {
        y += by > ay ? 1 : -1;
        error -= 2 * (bx - ax);
      }
    }
  }

  auto Triangle(TextureRenderer& renderer, int ax, int ay, int bx, int by, int cx, int cy, uint8_t r, uint8_t g, uint8_t b, uint8_t a) -> void {
    static constexpr auto line_points = [](int ax, int ay, int bx, int by) {
      std::vector<std::pair<int, int>> points;
      bool steep = std::abs(ax - bx) < std::abs(ay - by);
      if (steep) {
        std::swap(ax, ay);
        std::swap(bx, by);
      }
      if (ax > bx) {
        std::swap(ax, bx);
        std::swap(ay, by);
      }
      int y = ay;
      int error = 0;
      for (int x = ax; x <= bx; ++x) {
        if (steep) {
          points.emplace_back(y, x);
        } else {
          points.emplace_back(x, y);
        }
        error += 2 * std::abs(by - ay);
        if (error > bx - ax) {
          y += by > ay ? 1 : -1;
          error -= 2 * (bx - ax);
        }
      }
      return points;
    };

    // sort
    if (by < ay) {
      std::swap(ax, bx);
      std::swap(ay, by);
    }
    if (cy < ay) {
      std::swap(ax, cx);
      std::swap(ay, cy);
    }
    if (cy < by) {
      std::swap(bx, cx);
      std::swap(by, cy);
    }

    auto points_ab = line_points(ax, ay, bx, by);
    auto points_ac = line_points(ax, ay, cx, cy);
    auto points_bc = line_points(bx, by, cx, cy);

    int min_y = ay;
    int max_y = cy;
    int diff_y = max_y - min_y + 1;

    std::vector<std::vector<int>> vert_edges;
    vert_edges.resize(diff_y);

    for (const auto& [x, y] : points_ab) {
      auto& pairs = vert_edges[y - min_y];
      pairs.push_back(x);
    }

    for (const auto& [x, y] : points_ac) {
      auto& pairs = vert_edges[y - min_y];
      pairs.push_back(x);
    }

    for (const auto& [x, y] : points_bc) {
      auto& pairs = vert_edges[y - min_y];
      pairs.push_back(x);
    }

    int y = 0;
    for (const auto& pairs : vert_edges) {
      auto min_x = std::ranges::min(pairs);
      auto max_x = std::ranges::max(pairs);

      Line(renderer, min_x, y + min_y, max_x, y + min_y, r, g, b, a);
      y += 1;
    }

    // Line(renderer, ax, ay, bx, by, r, g, b, a);
    // Line(renderer, bx, by, cx, cy, r, g, b, a);
    // Line(renderer, cx, cy, ax, ay, r, g, b, a);
  }

  auto DrawTriangle(TextureRenderer& renderer) -> void {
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
  }

  auto FillWithRandomLines(TextureRenderer& renderer) -> void {
    std::srand(std::time(nullptr));
    for (int i = 0; i < num_lines; ++i) {
      int ax = rand() % renderer.GetWidth();
      int ay = rand() % renderer.GetHeight();
      int bx = rand() % renderer.GetWidth();
      int by = rand() % renderer.GetHeight();
      Line(renderer, ax, ay, bx, by, rand() % 255, rand() % 255, rand() % 255, rand() % 255);
    }
  }
}

Application::Application(app::Config config) : config_{std::move(config)}
{
  if (auto res = magic_enum::enum_cast<spdlog::level>(config_.log_level)) {
    spdlog::set_level(res.value());
  }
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

  if (auto res = CreateTexture(GetRenderer(), 800, 600); !res) {
    spdlog::error("model texture: {}", res.error());
    return false;
  } else {
    wireframe_renderer = std::make_unique<TextureRenderer>(std::move(*res), TextureRenderer::Config{
      .flip_y = true,
    });
  }

  if (auto res = CreateTexture(GetRenderer(), 128, 128); !res) {
    spdlog::error("wireframe texture: {}", res.error());
    return false;
  } else {
    triangles_renderer = std::make_unique<TextureRenderer>(std::move(*res), TextureRenderer::Config{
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

  if (auto res = ObjLoader::FromFile("assets/model/diablo3_pose.obj"); res.has_value()) {
    model = std::move(res.value());
    spdlog::info("Loaded model: num_verts={}, num_faces={}", model.NumVerts(), model.NumFaces());
  } else {
    spdlog::warn("Failed to load model: {}", res.error());
  }

  return true;
}

void Application::OnUpdate(double delta_time) {
  fps_queue[fps_idx] = delta_time;
  fps_idx = (fps_idx + 1) % fps_queue.size();

  double fps_sum = 0;
  for (double val : fps_queue) {
    fps_sum += val;
  }
  fps = 1.0 / (fps_sum / fps_queue.size());

  if (redraw) {
    drawing = true;
    texture_renderer->Lock();
    draw_thread = std::jthread{[](){
      Timer timer;
      FillWithRandomLines(*texture_renderer);
      draw_time = timer.Duration();
      drawing_done = true;
    }};

    redraw = false;
  }

  if (drawing && drawing_done) {
    texture_renderer->Unlock();
    drawing_done = false;
    drawing = false;
  }

  if (redraw_wireframe) {
    wireframe_renderer->BeginDrawing([](TextureRenderer& renderer, int width, int height) {
      renderer.Fill(0, 0, 0, 255);

      const float scale = 300.f;
      const Vec3 center{width / 2.0f, height / 2.0f, 0};

      for (const auto& face : model.GetFaces()) {
        Vec3 a = (model.VertAt(face[0]) * scale) + center;
        Vec3 b = (model.VertAt(face[1]) * scale) + center;
        Vec3 c = (model.VertAt(face[2]) * scale) + center;

        spdlog::trace("a=({}, {}, {})", a.x, a.y, a.z);
        spdlog::trace("b=({}, {}, {})", b.x, b.y, b.z);
        spdlog::trace("c=({}, {}, {})", c.x, c.y, c.z);

        Line(renderer, a.x, a.y, b.x, b.y, 255, 0, 0, 255);
        Line(renderer, a.x, a.y, c.x, c.y, 255, 0, 0, 255);
        Line(renderer, b.x, b.y, c.x, c.y, 255, 0, 0, 255);
      }
    });
    redraw_wireframe = false;
  }

  if (redraw_triangles) {
    triangles_renderer->BeginDrawing([](TextureRenderer& renderer, int width, int height) {
      Timer timer;

      renderer.Fill(0, 0, 0, 255);

      Triangle(renderer, 7, 45, 35, 100, 45, 60, 255, 0, 0, 255);
      Triangle(renderer, 120, 35, 90, 5, 45, 110, 255, 255, 255, 255);
      Triangle(renderer, 115, 83, 80, 90, 85, 120, 0, 255, 0, 255);

      triangles_draw_time = timer.Duration();
    });

    redraw_triangles = false;
  }
}

void Application::OnRender() {
  SDL_RenderTextureTiled(GetRenderer(), bg_texture.get(), nullptr, 1.0, nullptr);

  ImGuiKeyChord quit_chord = ImGuiMod_Ctrl | ImGuiKey_Q;

  if (ImGui::Shortcut(quit_chord, ImGuiInputFlags_RouteGlobal)) {
    Quit();
  }

  BeginImguiFrame();
  {
    if (ImGui::BeginMainMenuBar()) {
      if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Quit", ImGui::GetKeyChordName(quit_chord))) {
          Quit();
        }
        ImGui::EndMenu();
      }
      if (ImGui::BeginMenu("View")) {
        ImGui::EndMenu();
      }
      if (ImGui::BeginMenu("Window")) {
        ImGui::MenuItem("Demo", nullptr, &show_demo_window);
        ImGui::Separator();
        ImGui::MenuItem("01 - Lines", nullptr, &show_lines_window);
        ImGui::MenuItem("02 - Wireframe", nullptr, &show_wireframe_window);
        ImGui::MenuItem("03 - Triangles", nullptr, &show_triangles_window);
        ImGui::EndMenu();
      }
      if (ImGui::BeginMenu("Help")) {
        ImGui::EndMenu();
      }

      ImGui::EndMainMenuBar();
    }

    if (show_demo_window) {
      ImGui::ShowDemoWindow(&show_demo_window);
    }

    if (show_lines_window) {
      if (ImGui::Begin("01 - Lines", &show_lines_window)) {
        ImGui::Text("FPS: %6.1f", fps);
        ImGui::NewLine();
        ImGui::Text("Draw time: %.8lfs", draw_time.load());
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest);
        ImGui::Image((ImTextureID)(intptr_t)texture_renderer->GetTexture(), ImVec2(texture_renderer->GetWidth() * 4.0f, texture_renderer->GetHeight() * 4.0f));

        const char* status = "Ready";
        if (drawing && drawing_done) {
          status = "Done";
        } else if (drawing) {
          status = "Drawing...";
        }

        ImGui::Text("Status: %s", status);
        ImGui::SliderInt("Lines", &num_lines, 1024, 1<<24);
        ImGui::BeginDisabled(drawing.load());
        if (ImGui::Button("Redraw")) {
          redraw = true;
        }
        ImGui::EndDisabled();
      }
      ImGui::End();
    }

    if (show_wireframe_window) {
      if (ImGui::Begin("02 - Wireframe", &show_wireframe_window)) {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest);
        ImGui::Image((ImTextureID)(intptr_t)wireframe_renderer->GetTexture(), ImVec2(wireframe_renderer->GetWidth() * 1.0f, wireframe_renderer->GetHeight() * 1.0f));

        const char* status = "Ready";
        // if (drawing && drawing_done) {
        //   status = "Done";
        // } else if (drawing) {
        //   status = "Drawing...";
        // }

        ImGui::Text("Status: %s", status);
        ImGui::BeginDisabled(redraw_wireframe);
        if (ImGui::Button("Redraw")) {
          redraw_wireframe = true;
        }
        ImGui::EndDisabled();
      }
      ImGui::End();
    }

    if (show_triangles_window) {
      if (ImGui::Begin("03 - Triangles", &show_triangles_window)) {
        ImGui::Text("Draw time: %.8lfs", triangles_draw_time.load());

        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest);
        ImGui::Image((ImTextureID)(intptr_t)triangles_renderer->GetTexture(), ImVec2(triangles_renderer->GetWidth() * 2.0f, triangles_renderer->GetHeight() * 2.0f));

        const char* status = "Ready";
        // if (drawing && drawing_done) {
        //   status = "Done";
        // } else if (drawing) {
        //   status = "Drawing...";
        // }

        ImGui::Text("Status: %s", status);
        ImGui::BeginDisabled(redraw_triangles);
        if (ImGui::Button("Redraw")) {
          redraw_triangles = true;
        }
        ImGui::EndDisabled();
      }
      ImGui::End();
    }
  }
  EndImguiFrame();
}

void Application::OnCleanup() {
  bg_texture = nullptr;
  texture_renderer = nullptr;
  wireframe_renderer = nullptr;
}

void Application::OnResize() {
}

void Application::OnMouseMove(platform::MouseMoveEvent event) {
}
