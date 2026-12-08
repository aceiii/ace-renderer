#pragma once

#include "../core/base_application.hpp"
#include "config_policy.hpp"

namespace app {

  class Application : public core::BaseApplication {
  public:
    using ConfigPolicy = app::ConfigPolicy;

    Application(app::Config config);

    int Run() override;

  private:
    app::Config config_;
  };

}
