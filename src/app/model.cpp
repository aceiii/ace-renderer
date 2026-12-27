#include "model.hpp"

#include <cassert>


Model::Model(std::vector<Vec3>&& verts, std::vector<Face>&& faces)
  : verts_{std::move(verts)}, faces_{std::move(faces)}
{
}

void Model::AddVert(Vec3 vec){
  verts_.push_back(vec);
}

void Model::AddFacet(Model::Face face) {
  faces_.push_back(face);
}

Vec3 Model::VertAt(size_t index) const {
  assert(index < verts_.size() && "Index out of range");
  return verts_.at(index);
}

Vec3 Model::VertAt(size_t face_index, size_t vert_index) const {
  assert(face_index < facet_verts_.size() && "Facet index out of range");
  assert(vert_index < kVertsPerFace && "Vert index out of range");
  return verts_.at(faces_.at(face_index).at(vert_index));
}

size_t Model::NumVerts() const {
  return verts_.size();
}

size_t Model::NumFaces() const {
  return faces_.size();
}

const std::vector<Vec3>& Model::GetVerts() const {
  return verts_;
}

const std::vector<Model::Face>& Model::GetFaces() const {
  return faces_;
}
