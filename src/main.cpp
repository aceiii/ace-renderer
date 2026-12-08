#include "core/engine.hpp"
#include "app/application.hpp"


auto main(int argc, char* argv[]) -> int {
  core::Engine engine;
  return engine.Run<app::Application>(argc, argv);
}
