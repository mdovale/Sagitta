#include "sagitta/fan.hpp"

#include <cmath>
#include <limits>
#include <numbers>

namespace sagitta {
namespace {

constexpr double nan = std::numeric_limits<double>::quiet_NaN();

} // namespace

MeridionalRay meridional_ray_at_infinity(double field_deg, double pupil_y,
                                         double pupil_radius_mm,
                                         double pupil_z_mm) noexcept {
  const double theta = field_deg * std::numbers::pi / 180.0;
  return {{0.0, pupil_y * pupil_radius_mm, pupil_z_mm},
          {0.0, std::sin(theta), std::cos(theta)}};
}

TracedMeridionalRay trace_meridional_ray(double field_deg, double pupil_y,
                                         double pupil_radius_mm,
                                         double pupil_z_mm, double curvature,
                                         double n, double n_prime) noexcept {
  const MeridionalRay ray = meridional_ray_at_infinity(
      field_deg, pupil_y, pupil_radius_mm, pupil_z_mm);
  const Intersection hit =
      intersect_sphere(curvature, ray.origin, ray.direction);
  if (hit.status == IntersectionStatus::miss) {
    return {ray, hit, {RefractionStatus::refracted, {nan, nan, nan}}};
  }
  return {ray, hit, refract(ray.direction, hit.normal, n, n_prime)};
}

bool trace_meridional_fan(double field_deg, std::span<const double> pupil_y,
                          double pupil_radius_mm, double pupil_z_mm,
                          double curvature, double n, double n_prime,
                          std::span<TracedMeridionalRay> out) noexcept {
  if (pupil_y.size() != out.size()) {
    return false;
  }
  for (std::size_t i = 0; i < pupil_y.size(); ++i) {
    out[i] = trace_meridional_ray(field_deg, pupil_y[i], pupil_radius_mm,
                                  pupil_z_mm, curvature, n, n_prime);
  }
  return true;
}

} // namespace sagitta
