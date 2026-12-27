#include "obj_loader.hpp"

#include <filesystem>
#include <fstream>
#include <format>
#include <ranges>
#include <string_view>
#include <spdlog/spdlog.h>


using namespace std::literals::string_view_literals;

namespace fs = std::filesystem;

static auto StringSplit(std::string_view text, std::string_view delim) {
  std::vector<std::string> words;
  for (const auto& word : std::views::split(text, delim)) {
    words.emplace_back(word.begin(), word.end());
  }
  return words;
}

static Vec3 ParseVert(const std::string& line) {
  auto words = StringSplit(line.substr(2), " "sv);

  std::string a{words[0]};
  std::string b{words[1]};
  std::string c{words[2]};

  spdlog::warn("parse vert line: {}", line);
  spdlog::warn("parse vert: {}, {}, {}", a, b, c);

  return {std::stof(a), std::stof(b), std::stof(c)};
}

static Model::Face ParseFace(const std::string& line) {
  Model::Face face;

  size_t vert_idx = 0;
  for (const auto& word : StringSplit(line.substr(2), " "sv)) {
    size_t idx = word.find("/");
    if (idx != std::string::npos) {
      std::string part{word.substr(0, idx)};
      face[vert_idx++] = std::stoi(part) - 1;
    }
  }

  return face;
}

std::expected<Model, std::string> ObjLoader::FromFile(const std::string& filename) {
  fs::path filepath = fs::absolute(filename);

  std::error_code err;
  if (!fs::exists(filepath, err)) {
    return std::unexpected{err.message()};
  }

  std::ifstream file(filepath.string());
  if (!file) {
    return std::unexpected{std::strerror(errno)};
  }

  std::vector<Vec3> verts;
  std::vector<Model::Face> faces;

  std::string line;
  int line_no = 0;
  while (std::getline(file, line)) {
    spdlog::trace("line[{:04d}]: {}", line_no++, line);

    if (line.starts_with("v ")) {
      verts.emplace_back(ParseVert(line));
    } else if (line.starts_with("f ")) {
      faces.emplace_back(ParseFace(line));
    }
  }

  file.close();

  return Model{std::move(verts), std::move(faces)};
}
