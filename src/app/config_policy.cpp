#include "config_policy.hpp"


using namespace app;

void ConfigPolicy::Parse(argparse::ArgumentParser& parser) {
  parser.add_argument("--log-level")
      .help("Set the verbosity for logging")
      .default_value(std::string("info"))
      .nargs(1);
}

Config ConfigPolicy::Create(const argparse::ArgumentParser& parser) {
  return {
    .log_level = parser.get("--log-level"),
  };
}
