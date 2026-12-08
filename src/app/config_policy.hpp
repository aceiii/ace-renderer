#include "config.hpp"

#include <argparse/argparse.hpp>


namespace app {

  struct ConfigPolicy {
    using ConfigType = app::Config;
    static void Parse(argparse::ArgumentParser& parser);
    static Config Create(const argparse::ArgumentParser& parser);
  };

}
