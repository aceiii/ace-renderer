#include "engine.hpp"
#include "config_parser.hpp"
#include "../app/config_policy.hpp"

#include <iostream>
#include <argparse/argparse.hpp>
#include <magic_enum/magic_enum.hpp>
#include <spdlog/spdlog.h>


using namespace core;

namespace {

  bool SetLoggingLevel(const std::string &level_name) {
    auto level = magic_enum::enum_cast<spdlog::level>(level_name);
    if (level.has_value()) {
      spdlog::set_level(level.value());
      return true;
    }
    return false;
  }

}

