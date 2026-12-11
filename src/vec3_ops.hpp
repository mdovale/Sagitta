#ifndef GLASS_SRC_VEC3_OPS_HPP
#define GLASS_SRC_VEC3_OPS_HPP

#include "glass/vec3.hpp"

namespace glass::detail {

inline double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

} // namespace glass::detail

#endif
