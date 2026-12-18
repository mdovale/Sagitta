#ifndef SAGITTA_INTERSECT_ADJOINT_HPP
#define SAGITTA_INTERSECT_ADJOINT_HPP

#include "sagitta/intersect.hpp"

namespace sagitta {

struct SphereCurvatureAdjoint {
  IntersectionStatus status;
  double dt_dc; // mm^2; quiet NaN unless status is hit
};

// Partial of the intersection distance with respect to curvature.
// The distance is in mm and the curvature is in 1/mm, so the partial
// is in mm^2. CPU fp64. This is not a GPU kernel. On a miss, dt_dc is
// a quiet NaN.
[[nodiscard]] SphereCurvatureAdjoint
intersect_sphere_dt_dc(double curvature, Vec3 origin, Vec3 direction) noexcept;

} // namespace sagitta

#endif
