#pragma once

#include "platform/sdl_application.hpp"
#include "config_policy.hpp"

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
  };

}
