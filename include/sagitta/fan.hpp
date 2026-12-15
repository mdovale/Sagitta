#ifndef SAGITTA_FAN_HPP
#define SAGITTA_FAN_HPP

#include "sagitta/intersect.hpp"
#include "sagitta/refract.hpp"

#include <cstddef>
#include <span>

namespace sagitta {

// A meridional ray of an object at infinity. origin is in mm. direction is a
// unit vector and is not renormalized after it is formed.
struct MeridionalRay {
  Vec3 origin;
  Vec3 direction;
};

// Intersection with one surface, then refraction on a hit. On a miss,
// refraction is not computed: its direction is NaN and its status is unused.
struct TracedMeridionalRay {
  MeridionalRay ray;
  Intersection intersection;
  Refraction refraction;
};

// Object at infinity. field_deg is the field angle in degrees, measured from
// +z and positive toward +y. pupil_y is the normalized pupil coordinate Py.
// The entrance pupil is the disk of radius pupil_radius_mm in the plane
// z = pupil_z_mm, centred on the axis. It is an input, not a pupil solved
// from a stop. The ray passes through (0, Py·pupil_radius_mm, pupil_z_mm)
// with direction (0, sin θ, cos θ), where θ is field_deg converted to radians.
[[nodiscard]] MeridionalRay
meridional_ray_at_infinity(double field_deg, double pupil_y,
                           double pupil_radius_mm, double pupil_z_mm) noexcept;

// Traces that ray with intersect_sphere and, on a hit, refract.
[[nodiscard]] TracedMeridionalRay
trace_meridional_ray(double field_deg, double pupil_y, double pupil_radius_mm,
                     double pupil_z_mm, double curvature, double n,
                     double n_prime) noexcept;

// One traced ray per pupil coordinate, in order. Returns false, and writes
// nothing, when the two spans have different sizes.
[[nodiscard]] bool
trace_meridional_fan(double field_deg, std::span<const double> pupil_y,
                     double pupil_radius_mm, double pupil_z_mm,
                     double curvature, double n, double n_prime,
                     std::span<TracedMeridionalRay> out) noexcept;

} // namespace sagitta

#endif
