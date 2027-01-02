#include "application.hpp"
#include "app/timer.hpp"
#include "app/texture.hpp"
#include "app/texture_renderer.hpp"
#include "app/obj_loader.hpp"

#include <expected>
#include <iostream>
#include <thread>
#include <argparse/argparse.hpp>
#include <magic_enum/magic_enum.hpp>
#include <spdlog/spdlog.h>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <oneapi/tbb.h>
#include <blend2d/blend2d.h>


using namespace app;

namespace {
  bool show_demo_window = false;

  Texture bg_texture = nullptr;

  std::array<double, 10> fps_queue;
  int fps_idx = 0;
  float fps = 0.0f;

  int num_lines = 2<<20;
  Model model;

  int triangle_mode = 0;

  std::unique_ptr<DrawableWindow> blend2d_demo_window;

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

  auto Triangle2(TextureRenderer& renderer, int ax, int ay, int bx, int by, int cx, int cy, uint8_t r, uint8_t g, uint8_t b, uint8_t a) -> void {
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
  }

  auto Triangle1(TextureRenderer& renderer, int ax, int ay, int bx, int by, int cx, int cy, uint8_t r, uint8_t g, uint8_t b, uint8_t a) -> void {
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

    int total_height = cy - ay;

    if (ay != by) {
      int segment_height = by - ay;
      for (int y = ay; y <= by; ++y) {
        int x1 = ax + ((cx - ax) * (y - ay)) / total_height;
        int x2 = ax + ((bx - ax) * (y - ay)) / segment_height;
        for (int x = std::min(x1, x2); x < std::max(x1, x2); ++x) {
          renderer.Plot(x, y, r, g, b, a);
        }
      }
    }

    if (by != cy) {
      int segment_height = cy - by;
      for (int y = by; y <= cy; ++y) {
        int x1 = ax + ((cx - ax) * (y - ay)) / total_height;
        int x2 = bx + ((cx - bx) * (y - by)) / segment_height;
        for (int x = std::min(x1, x2); x < std::max(x1, x2); ++x) {
          renderer.Plot(x, y, r, g, b, a);
        }
      }
    }
  }

  inline auto SignedTriangleArea(int ax, int ay, int bx, int by, int cx, int cy) -> double {
    return 0.5 * ((by - ay) * (bx + ax) + (cy - by) * (cx + bx) + (ay - cy) * (ax + cx));
  }

  auto Triangle(TextureRenderer& renderer, int ax, int ay, int bx, int by, int cx, int cy, uint8_t r, uint8_t g, uint8_t b, uint8_t a) -> void {
    int min_x = std::min(std::min(ax, bx), cx);
    int max_x = std::max(std::max(ax, bx), cx);
    int min_y = std::min(std::min(ay, by), cy);
    int max_y = std::max(std::max(ay, by), cy);
    double total_area = SignedTriangleArea(ax, ay, bx, by, cx, cy);

    for (int y = min_y; y < max_y; ++y) {
      for (int x = min_x; x < max_x; ++x) {
        double alpha = SignedTriangleArea(x, y, bx, by, cx, cy) / total_area;
        double beta = SignedTriangleArea(x, y, cx, cy, ax, ay) / total_area;
        double gamma = SignedTriangleArea(x, y, ax, ay, bx, by) / total_area;
        if (alpha < 0 || beta < 0 || gamma < 0) {
          continue;
        }

        renderer.Plot(x, y, r, g, b, a);
      }
    }
  }

  auto Triangle3(TextureRenderer& renderer, int ax, int ay, int bx, int by, int cx, int cy, uint8_t r, uint8_t g, uint8_t b, uint8_t a) -> void {
    int min_x = std::min(std::min(ax, bx), cx);
    int max_x = std::max(std::max(ax, bx), cx);
    int min_y = std::min(std::min(ay, by), cy);
    int max_y = std::max(std::max(ay, by), cy);
    double total_area = SignedTriangleArea(ax, ay, bx, by, cx, cy);

    oneapi::tbb::parallel_for(oneapi::tbb::blocked_range2d<int>(min_y, max_y, min_x, max_x), [=, &renderer](const auto& range) {
      for (int y = range.rows().begin(); y < range.rows().end(); ++y) {
        for (int x = range.cols().begin(); x < range.cols().end(); ++x) {
          double alpha = SignedTriangleArea(x, y, bx, by, cx, cy) / total_area;
          double beta = SignedTriangleArea(x, y, cx, cy, ax, ay) / total_area;
          double gamma = SignedTriangleArea(x, y, ax, ay, bx, by) / total_area;
          if (alpha < 0 || beta < 0 || gamma < 0) {
            continue;
          }

          renderer.Plot(x, y, r, g, b, a);
        }
      }
    });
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

    SDL_SetRenderTarget(GetRenderer(), bg_texture.get());
    SDL_SetRenderDrawColor(GetRenderer(), 21, 23, 24, 255);
    SDL_RenderClear(GetRenderer());
    SDL_SetRenderDrawColor(GetRenderer(), 51, 53, 54, 128);
    SDL_RenderLine(GetRenderer(), 0.5f, 0.5f, 0.5f, 15.5f);
    SDL_RenderLine(GetRenderer(), 0.5f, 0.5f, 15.5f, 0.5f);
    SDL_SetRenderTarget(GetRenderer(), nullptr);
  }

  if (auto res = ObjLoader::FromFile("assets/model/diablo3_pose.obj"); res.has_value()) {
    model = std::move(res.value());
    spdlog::info("Loaded model: num_verts={}, num_faces={}", model.NumVerts(), model.NumFaces());
  } else {
    spdlog::warn("Failed to load model: {}", res.error());
  }

  blend2d_demo_window = std::make_unique<DrawableWindow>(DrawableWindowConfig{
    .title = "Blend2D Demo",
    .width = 480,
    .height = 480,
    .scale = 1.0f,
    .show_window = false,
    .redraw_on_show = true,
    .renderer = GetRenderer(),
    .pixel_format = SDL_PIXELFORMAT_ARGB8888,
    .on_redraw = [](TextureRenderer& renderer) {
      int width = renderer.GetWidth();
      int height = renderer.GetHeight();

      BLImage bl_image;
      bl_image.create_from_data_mut(width, height, BL_FORMAT_PRGB32, renderer.PixelData(), renderer.GetPitch());

      BLContext ctx(bl_image);

      {
        BLGradient linear(BLLinearGradientValues(0, 0, 0, 480));
        linear.add_stop(0.0, BLRgba32(0xFFFFFFFF));
        linear.add_stop(0.5, BLRgba32(0xFF5FAFDF));
        linear.add_stop(1.0, BLRgba32(0xFF2F5FDF));

        ctx.set_fill_style(linear);
        ctx.fill_round_rect(40.0, 40.0, 400.0, 400.0, 45.5);
      }

      {
        BLGradient linear(BLLinearGradientValues(0, 0, 0, 480));
        linear.add_stop(0.0, BLRgba32(0xFFFFFFFF));
        linear.add_stop(0.5, BLRgba32(0xFFFF1F7F));
        linear.add_stop(1.0, BLRgba32(0xFF1F7FFF));

        BLPath path;
        path.move_to(119, 49);
        path.cubic_to(259, 29, 99, 279, 275, 267);
        path.cubic_to(537, 245, 300, -170, 274, 430);
        path.transform(BLMatrix2D::make_scaling(0.8));
        path.transform(BLMatrix2D::make_translation(45, 45));

        ctx.set_stroke_width(15);
        ctx.set_stroke_start_cap(BL_STROKE_CAP_ROUND);
        ctx.set_stroke_end_cap(BL_STROKE_CAP_BUTT);
        ctx.stroke_path(path, linear);
      }

      ctx.end();
    },
    .on_draw_ui = []() {
    },
  });

  drawable_windows_.emplace_back(std::make_unique<DrawableWindow>(DrawableWindowConfig{
    .title = "01 - Lines",
    .width = 64,
    .height = 64,
    .scale = 4.0f,
    .show_window = false,
    .redraw_on_show = true,
    .renderer = GetRenderer(),
    .on_redraw = [](TextureRenderer& renderer) {
      FillWithRandomLines(renderer);
    },
    .on_draw_ui = []() {
      ImGui::SliderInt("Lines", &num_lines, 1024, 1<<24);
    },
  }));

  drawable_windows_.emplace_back(std::make_unique<DrawableWindow>(DrawableWindowConfig{
    .title = "02 - Wireframe",
    .width = 800,
    .height = 600,
    .scale = 1.0f,
    .show_window = true,
    .redraw_on_show = true,
    .renderer = GetRenderer(),
    .on_redraw = [](TextureRenderer& renderer) {
      renderer.Fill(0, 0, 0, 255);

      const float scale = 300.f;
      const Vec3 center{renderer.GetWidth() / 2.0f, renderer.GetHeight() / 2.0f, 0};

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
    },
  }));

  drawable_windows_.emplace_back(std::make_unique<DrawableWindow>(DrawableWindowConfig{
    .title = "03 - Filled Triangles",
    .width = 128,
    .height = 128,
    .scale = 1.0f,
    .show_window = true,
    .redraw_on_show = true,
    .renderer = GetRenderer(),
    .on_redraw = [](TextureRenderer& renderer) {
      renderer.Fill(0, 0, 0, 255);

      if (triangle_mode == 0) {
        Triangle(renderer, 7, 45, 35, 100, 45, 60, 255, 0, 0, 255);
        Triangle(renderer, 120, 35, 90, 5, 45, 110, 255, 255, 255, 255);
        Triangle(renderer, 115, 83, 80, 90, 85, 120, 0, 255, 0, 255);
      } else if (triangle_mode == 1) {
        Triangle1(renderer, 7, 45, 35, 100, 45, 60, 255, 0, 0, 255);
        Triangle1(renderer, 120, 35, 90, 5, 45, 110, 255, 255, 255, 255);
        Triangle1(renderer, 115, 83, 80, 90, 85, 120, 0, 255, 0, 255);
      } else if (triangle_mode == 2) {
        Triangle2(renderer, 7, 45, 35, 100, 45, 60, 255, 0, 0, 255);
        Triangle2(renderer, 120, 35, 90, 5, 45, 110, 255, 255, 255, 255);
        Triangle2(renderer, 115, 83, 80, 90, 85, 120, 0, 255, 0, 255);
      } else if (triangle_mode == 3) {
        Triangle3(renderer, 7, 45, 35, 100, 45, 60, 255, 0, 0, 255);
        Triangle3(renderer, 120, 35, 90, 5, 45, 110, 255, 255, 255, 255);
        Triangle3(renderer, 115, 83, 80, 90, 85, 120, 0, 255, 0, 255);
      }
    },
    .on_draw_ui = []() {
      ImGui::SliderInt("Triangle draw mode", &triangle_mode, 0, 3);
    },
  }));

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

  for (auto& window : drawable_windows_) {
    window->Update(delta_time);
  }

  blend2d_demo_window->Update(delta_time);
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
        blend2d_demo_window->ImGuiMenuItem();
        ImGui::Separator();
        for (auto& window : drawable_windows_) {
          ImGui::MenuItem(window->GetTitle().c_str(), nullptr, &window->ShowWindow());
        }
        ImGui::EndMenu();
      }
      if (ImGui::BeginMenu("Help")) {
        ImGui::EndMenu();
      }

      ImGui::EndMainMenuBar();
    }

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    float height = ImGui::GetFrameHeight();

    if (ImGui::BeginViewportSideBar("##MainStatusBar", viewport, ImGuiDir_Down, height, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_MenuBar)) {
      if (ImGui::BeginMenuBar()) {
        std::string_view status_text = "Idle";
        ImGui::Text("%s", status_text.data());

        std::string right_text = fmt::format("FPS: {:6.1f}", fps);
        float text_width = ImGui::CalcTextSize(right_text.c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - text_width - ImGui::GetStyle().ItemSpacing.x);
        ImGui::Text("%s", right_text.c_str());

        ImGui::EndMenuBar();
      }
      ImGui::End();
    }

    if (show_demo_window) {
      ImGui::ShowDemoWindow(&show_demo_window);
    }

    blend2d_demo_window->Render();

    for (auto& window : drawable_windows_) {
      window->Render();
    }
  }
  EndImguiFrame();
}

void Application::OnCleanup() {
  bg_texture = nullptr;
}

void Application::OnResize() {
}

void Application::OnMouseMove(platform::MouseMoveEvent event) {
}
