#pragma once

#include <cstdio>
#include <memory>

#include "base_application.hpp"
#include "config_parser.hpp"


namespace core {

  class Engine {
  public:
    template<typename TApp>
    int Run(int argc, char* argv[]) {
      using ConfigPolicy = typename TApp::ConfigPolicy;

      auto config = core::ConfigParser<ConfigPolicy>::Parse(argc, argv);
      if (!config) {
        std::cerr << config.error();
        return EXIT_FAILURE;
      }

      app_ = std::make_unique<TApp>(*config);
      return app_->Run();
    }

  private:
    std::unique_ptr<core::BaseApplication> app_;
  };

}
