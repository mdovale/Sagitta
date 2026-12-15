#ifndef SAGITTA_TRANSFER_HPP
#define SAGITTA_TRANSFER_HPP

#include "sagitta/fan.hpp"

#include <span>

namespace sagitta {

// One meridional ray through two surfaces. The pupil is an input, as in
// meridional_ray_at_infinity. Surface 1 has its vertex at the origin of the
// ray's frame. thickness_mm places surface 2's vertex at (0, 0, thickness_mm)
// in that frame, positive when the vertex lies at +z. There is no tilt and no
// decenter. Surface 2 is traced in its own local frame: the outgoing point of
// surface 1 with that vertex subtracted, and the outgoing direction copied
// and not renormalized.
//
// If surface 1 misses or is total internal reflection, surface 2 is not
// traced. at_second and the second-surface geometry and direction are NaN,
// and the second statuses are unused. On a miss at surface 2, refraction
// there is not computed: its direction is NaN and its status is unused.
struct TwoSurfaceTrace {
  TracedMeridionalRay first;
  MeridionalRay at_second;
  Intersection second_intersection;
  Refraction second_refraction;
};

[[nodiscard]] TwoSurfaceTrace trace_meridional_two_surfaces(
    double field_deg, double pupil_y, double pupil_radius_mm, double pupil_z_mm,
    double curvature, double n, double n_prime, double thickness_mm,
    double curvature_2, double n_after) noexcept;

// One traced ray per pupil coordinate, in order, through both surfaces.
// Returns false, and writes nothing, when the two spans have different sizes.
[[nodiscard]] bool trace_meridional_fan_two_surfaces(
    double field_deg, std::span<const double> pupil_y, double pupil_radius_mm,
    double pupil_z_mm, double curvature, double n, double n_prime,
    double thickness_mm, double curvature_2, double n_after,
    std::span<TwoSurfaceTrace> out) noexcept;

} // namespace sagitta

#endif
