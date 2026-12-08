#pragma once

#include <expected>
#include <format>
#include <string>

#include <argparse/argparse.hpp>


namespace core {

  template<typename Policy>
  class ConfigParser {
  public:
    using ConfigType = typename Policy::ConfigType;

    static std::expected<ConfigType, std::string> Parse(int argc, char* argv[]) {
      argparse::ArgumentParser program("ace-renderer", "0.0.1");

      Policy::Parse(program);

      try {
        program.parse_args(argc, argv);
      } catch (const std::exception &err) {
        return std::unexpected{std::format("{}\n{}", err.what(), program.help().str())};
      }

      return Policy::Create(program);
    }
  };

}
