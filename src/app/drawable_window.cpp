#include "app/drawable_window.hpp"
#include "app/timer.hpp"

#include <imgui.h>
#include <imgui_internal.h>
#include <spdlog/spdlog.h>


DrawableWindow::DrawableWindow(DrawableWindowConfig config) {
  title_ = std::move(config.title);
  width_ = config.width;
  height_ = config.height;
  scale_ = config.scale;
  show_window_ = config.show_window;
  redraw_on_show_window_ = config.redraw_on_show;
  on_redraw_ = std::move(config.on_redraw);
  on_draw_ui_ = std::move(config.on_draw_ui);

  SDL_PixelFormat pixel_format = config.pixel_format.value_or(kTextureDefaultPixelFormat);

  if (auto res = CreateTexture(config.renderer, width_, height_, pixel_format)) {
    texture_renderer_ = std::make_unique<TextureRenderer>(std::move(res.value()), TextureRenderer::Config{
      .flip_y = true,
    });
  } else {
    spdlog::warn("Failed to create drawable window texture: {}", res.error());
  }
}

const std::string& DrawableWindow::GetTitle() const {
  return title_;
}

bool& DrawableWindow::ShowWindow() {
  return show_window_;
}

void DrawableWindow::SetShowWindow(bool show) {
  show_window_ = show;
}

void DrawableWindow::Redraw() {
  Cancel();
  redraw_ = true;
}

void DrawableWindow::Cancel() {
  if (draw_thread_.joinable()) {
    draw_thread_.request_stop();
    draw_thread_.join();
  }
}

void DrawableWindow::Update(double delta_time) {
  if (!window_visible_ && show_window_ && redraw_on_show_window_) {
    spdlog::warn("Requesting window to be redrawn because it is shown");
    redraw_ = true;
  }
  window_visible_ = show_window_;

  if (redraw_) {
    drawing_ = true;
    texture_renderer_->Lock();

    draw_thread_ = std::jthread{[this]() {
      Timer timer;
      on_redraw_(*texture_renderer_);
      draw_time_ = timer.Duration();
      drawing_done_ = true;
    }};

    redraw_ = false;
  }

  if (drawing_ && drawing_done_) {
    texture_renderer_->Unlock();
    drawing_done_ = false;
    drawing_ = false;
  }
}

void DrawableWindow::Render() {
  if (show_window_) {
    if (ImGui::Begin(title_.c_str(), &show_window_)) {
      ImGui::Text("Draw time: %.8lfs", draw_time_.load());
      ImDrawList* draw_list = ImGui::GetWindowDrawList();
      draw_list->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest);
      ImGui::Image((ImTextureID)(intptr_t)texture_renderer_->GetTexture(), ImVec2(texture_renderer_->GetWidth() * scale_, texture_renderer_->GetHeight() * scale_));

      const char* status = "Ready";
      if (drawing_ && drawing_done_) {
        status = "Done";
      } else if (drawing_) {
        status = "Drawing...";
      }

      ImGui::Text("Status: %s", status);

      if (on_draw_ui_) {
        on_draw_ui_();
      }

      ImGui::BeginDisabled(drawing_.load());
      if (ImGui::Button("Redraw")) {
        redraw_ = true;
      }
      ImGui::EndDisabled();
    }
    ImGui::End();
  }
}

bool DrawableWindow::ImGuiMenuItem() {
  return ImGui::MenuItem(title_.c_str(), nullptr, &show_window_);
}
