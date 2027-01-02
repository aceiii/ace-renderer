#pragma once

#include "app/texture_renderer.hpp"
#include "platform/sdl_application.hpp"

#include <atomic>
#include <functional>
#include <optional>
#include <memory>
#include <string>
#include <thread>
#include <SDL3/SDL_pixels.h>


using DrawableCallback = std::function<void(TextureRenderer& texture_renderer)>;
using UiCallback = std::function<void()>;

struct DrawableWindowConfig {
  std::string title;
  size_t width;
  size_t height;
  float scale;
  bool show_window;
  bool redraw_on_show;
  SDL_Renderer* renderer;
  DrawableCallback on_redraw;
  UiCallback on_draw_ui;
  std::optional<SDL_PixelFormat> pixel_format;
};


class DrawableWindow {
public:
  DrawableWindow(DrawableWindowConfig spec);
  ~DrawableWindow() = default;

  const std::string& GetTitle() const;

  bool& ShowWindow();
  void SetShowWindow(bool show);
  void Redraw();
  void Cancel();
  void Update(double delta_time);
  void Render();

  bool ImGuiMenuItem();

private:
  std::string title_{};
  size_t width_{};
  size_t height_{};
  float scale_{};
  DrawableCallback on_redraw_{};
  UiCallback on_draw_ui_{};

  bool window_visible_{false};
  bool show_window_{false};
  bool redraw_on_show_window_{false};
  bool redraw_{false};
  std::atomic<double> draw_time_{0.0};
  std::atomic<bool> drawing_{false};
  std::atomic<bool> drawing_done_{false};
  std::jthread draw_thread_{};
  std::unique_ptr<TextureRenderer> texture_renderer_{};
};
