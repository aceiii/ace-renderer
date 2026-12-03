#include "app_config.hpp"

#include <argparse/argparse.hpp>


struct AppConfigPolicy {
  using ConfigType = AppConfig;
  static void Parse(argparse::ArgumentParser& parser);
  static AppConfig Create(const argparse::ArgumentParser& parser);
};
