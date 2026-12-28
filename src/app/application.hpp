#pragma once

#include "app/config_policy.hpp"
#include "app/drawable_window.hpp"
#include "platform/sdl_application.hpp"

#include <vector>


namespace app {

  class Application : public platform::SDLApplication {
  public:
    using ConfigPolicy = app::ConfigPolicy;

    Application(app::Config config);

    bool OnInitialize() override;
    void OnUpdate(double delta_time) override;
    void OnRender() override;
    void OnCleanup() override;
    void OnResize() override;
    void OnMouseMove(platform::MouseMoveEvent event) override;

  private:
    app::Config config_;
    std::vector<std::unique_ptr<DrawableWindow>> drawable_windows_;
  };

}
