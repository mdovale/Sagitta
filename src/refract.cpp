#include "sagitta/refract.hpp"

#include "vec3_ops.hpp"

#include <cmath>
#include <limits>

namespace sagitta {

Refraction refract(Vec3 direction, Vec3 normal, double n,
                   double n_prime) noexcept {
  constexpr double nan = std::numeric_limits<double>::quiet_NaN();

  const double mu = n / n_prime;
  const double cos_i = detail::dot(direction, normal);
  const double k = 1.0 - mu * mu * (1.0 - cos_i * cos_i);
  if (k < 0.0) {
    return {RefractionStatus::total_internal_reflection, {nan, nan, nan}};
  }

  const double sign = cos_i >= 0.0 ? 1.0 : -1.0;
  const double g = sign * std::sqrt(k) - mu * cos_i;
  return {RefractionStatus::refracted,
          {mu * direction.x + g * normal.x, mu * direction.y + g * normal.y,
           mu * direction.z + g * normal.z}};
}

} // namespace sagitta
