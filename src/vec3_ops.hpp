#ifndef SAGITTA_SRC_VEC3_OPS_HPP
#define SAGITTA_SRC_VEC3_OPS_HPP

#include "sagitta/vec3.hpp"

namespace sagitta::detail {

inline double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

} // namespace sagitta::detail

#endif
