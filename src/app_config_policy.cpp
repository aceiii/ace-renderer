#include "app_config_policy.hpp"


void AppConfigPolicy::Parse(argparse::ArgumentParser& parser) {
  parser.add_argument("--log-level")
      .help("Set the verbosity for logging")
      .default_value(std::string("info"))
      .nargs(1);
}

AppConfig AppConfigPolicy::Create(const argparse::ArgumentParser& parser) {
  return {
    .log_level = parser.get("--log-level"),
  };
}
