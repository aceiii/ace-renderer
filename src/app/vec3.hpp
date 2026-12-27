#pragma once


struct Vec3 {
  float x, y, z;
};

inline Vec3 operator*(const Vec3& lhs, float rhs) {
  return {lhs.x * rhs, lhs.y * rhs, lhs.z * rhs};
}

inline Vec3 operator*(float lhs, const Vec3& rhs) {
  return {lhs * rhs.x, lhs * rhs.y, lhs * rhs.z};
}

inline Vec3 operator+(const Vec3& lhs, const Vec3& rhs) {
  return {lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z};
}

inline Vec3 operator-(const Vec3& lhs, const Vec3& rhs) {
  return {lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z};
}
