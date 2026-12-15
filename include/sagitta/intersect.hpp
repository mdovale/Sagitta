#ifndef SAGITTA_INTERSECT_HPP
#define SAGITTA_INTERSECT_HPP

#include "sagitta/vec3.hpp"

namespace sagitta {

enum class IntersectionStatus { hit, miss };

// On miss, t, point and normal are NaN.
struct Intersection {
  IntersectionStatus status;
  double t;    // mm along the ray
  Vec3 point;  // origin + t * direction
  Vec3 normal; // (-c x, -c y, 1 - c z), oriented toward +z at the vertex
};

// Intersects origin + t * direction with c(x^2 + y^2 + z^2) - 2z = 0: vertex
// at the origin, curvature c in 1/mm, and c = 0 is the plane z = 0. Only the
// vertex hemisphere 1 - c z > 0 belongs to the surface, and the hit is the
// smallest t > 0 on it. direction must be a unit vector; it is used as given
// and not renormalized.
[[nodiscard]] Intersection intersect_sphere(double curvature, Vec3 origin,
                                            Vec3 direction) noexcept;

} // namespace sagitta

#endif
