#pragma once

#include "app/model.hpp"

#include <expected>
#include <string>


class ObjLoader final {
public:
  static std::expected<Model, std::string> FromFile(const std::string& filename);
};
