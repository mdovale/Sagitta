#ifndef SAGITTA_TRACE_SPHERE_METAL_HPP
#define SAGITTA_TRACE_SPHERE_METAL_HPP

#include "sagitta/sphere_trace.hpp"

#include <cstddef>

namespace sagitta {

// Runs trace_sphere on the system default Metal device. On failure, writes a
// NUL-terminated message into error when error_capacity > 0, and leaves trace
// with NaN fields. trace is meaningful only when the function returns true.
[[nodiscard]] bool trace_sphere_metal(double curvature, Vec3 origin,
                                      Vec3 direction, double n, double n_prime,
                                      SphereTrace &trace, char *error,
                                      std::size_t error_capacity) noexcept;

// Writes the system default device name. Returns false when no device exists.
[[nodiscard]] bool metal_device_name(char *destination,
                                     std::size_t destination_capacity,
                                     char *error,
                                     std::size_t error_capacity) noexcept;

} // namespace sagitta

#endif
