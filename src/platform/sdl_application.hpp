#pragma once

#include "core/base_application.hpp"

#include <memory>


namespace platform {

  struct MouseMoveEvent{
    float x;
    float y;
    float dx;
    float dy;
  };

  class SDLApplication : public core::BaseApplication {
  public:
    SDLApplication();
    ~SDLApplication();

    int Run() override;

    virtual bool OnInitialize() = 0;
    virtual void OnUpdate(double delta_time) = 0;
    virtual void OnRender() = 0;
    virtual void OnCleanup() = 0;

    virtual void OnResize() {}
    virtual void OnMouseMove(MouseMoveEvent event) {}

  private:
    bool Initialize();
    void MainLoop();
    void Update(double delta_time);
    void Render();
    void Cleanup();

    struct Context;
    std::unique_ptr<Context> context_;
  };

}
