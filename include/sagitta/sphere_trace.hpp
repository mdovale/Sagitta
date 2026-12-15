#ifndef SAGITTA_SPHERE_TRACE_HPP
#define SAGITTA_SPHERE_TRACE_HPP

#include "sagitta/vec3.hpp"

namespace sagitta {

enum class TraceStatus {
  refracted = 0,
  total_internal_reflection = 1,
  miss = 2
};

// On miss, t, point and normal are NaN. direction is NaN unless the status
// is refracted. A GPU launch writes fp32 results promoted into these fp64
// fields; that promotion is exact.
struct SphereTrace {
  TraceStatus status;
  double t;
  Vec3 point;
  Vec3 normal;
  Vec3 direction;
};

// Round one fp64 scalar to fp32. With the default rounding mode this is
// IEEE-754 roundTiesToEven. GPU kernels consume these values and do not
// renormalize a direction after the conversion.
[[nodiscard]] inline float round_to_fp32(double value) noexcept {
  return static_cast<float>(value);
}

} // namespace sagitta

#endif
