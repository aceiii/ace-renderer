#pragma once

#include "app/vec3.hpp"

#include <array>
#include <vector>


class Model {
public:
  static constexpr int kVertsPerFace = 3;

  using Face = std::array<size_t, kVertsPerFace>;

  Model() = default;
  Model(std::vector<Vec3>&& verts, std::vector<Face>&& facet_verts);
  ~Model() = default;

  void AddVert(Vec3 vec);
  void AddFacet(Face face);

  Vec3 VertAt(size_t index) const;
  Vec3 VertAt(size_t face, size_t vert_index) const;

  size_t NumVerts() const;
  size_t NumFaces() const;

  const std::vector<Vec3>& GetVerts() const;
  const std::vector<Face>& GetFaces() const;

private:
  std::vector<Vec3> verts_{};
  std::vector<Face> faces_{};

};
