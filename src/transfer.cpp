#include "glass/transfer.hpp"

#include <limits>

namespace glass {
namespace {

constexpr double nan = std::numeric_limits<double>::quiet_NaN();
constexpr Vec3 nan3{nan, nan, nan};

TwoSurfaceTrace not_traced(TracedMeridionalRay first) {
  return {first,
          {nan3, nan3},
          {IntersectionStatus::miss, nan, nan3, nan3},
          {RefractionStatus::refracted, nan3}};
}

} // namespace

TwoSurfaceTrace trace_meridional_two_surfaces(
    double field_deg, double pupil_y, double pupil_radius_mm, double pupil_z_mm,
    double curvature, double n, double n_prime, double thickness_mm,
    double curvature_2, double n_after) noexcept {
  const TracedMeridionalRay first = trace_meridional_ray(
      field_deg, pupil_y, pupil_radius_mm, pupil_z_mm, curvature, n, n_prime);
  if (first.intersection.status != IntersectionStatus::hit ||
      first.refraction.status != RefractionStatus::refracted) {
    return not_traced(first);
  }

  const Vec3 point = first.intersection.point;
  const MeridionalRay at_second{{point.x, point.y, point.z - thickness_mm},
                                first.refraction.direction};
  const Intersection hit =
      intersect_sphere(curvature_2, at_second.origin, at_second.direction);
  if (hit.status == IntersectionStatus::miss) {
    return {first, at_second, hit, {RefractionStatus::refracted, nan3}};
  }
  return {first, at_second, hit,
          refract(at_second.direction, hit.normal, n_prime, n_after)};
}

} // namespace glass
