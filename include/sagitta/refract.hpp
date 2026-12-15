#ifndef SAGITTA_REFRACT_HPP
#define SAGITTA_REFRACT_HPP

#include "sagitta/vec3.hpp"

namespace sagitta {

enum class RefractionStatus { refracted, total_internal_reflection };

// On total internal reflection, direction is NaN.
struct Refraction {
  RefractionStatus status;
  Vec3 direction;
};

// Vector Snell's law at a surface with unit normal `normal`, from index n on
// the incident side to n_prime on the transmitted side. With mu = n / n_prime
// and cos I = direction . normal, k = 1 - mu^2 (1 - cos^2 I); k < 0 is total
// internal reflection. Otherwise the result is
// mu d + (sgn(cos I) sqrt(k) - mu cos I) normal, with sgn(0) = +1, so it lies
// on the same side of the surface as d for either orientation of the normal.
// direction and normal must be unit vectors; neither is renormalized.
[[nodiscard]] Refraction refract(Vec3 direction, Vec3 normal, double n,
                                 double n_prime) noexcept;

} // namespace sagitta

#endif
