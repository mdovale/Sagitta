#ifndef SAGITTA_TRACE_SPHERE_CUDA_HPP
#define SAGITTA_TRACE_SPHERE_CUDA_HPP

#include "sagitta/sphere_trace.hpp"

#include <cstddef>

namespace sagitta {

// Versions are CUDA's packed integers: major * 1000 + minor * 10.
struct CudaRuntime {
  int driver_version;
  int runtime_version;
  int capability_major;
  int capability_minor;
  char device_name[256];
};

// Fills info for device 0. On failure, writes a message into error.
[[nodiscard]] bool cuda_runtime_info(CudaRuntime &info, char *error,
                                     std::size_t error_capacity) noexcept;

// Runs trace_sphere on CUDA device 0. On failure, writes a NUL-terminated
// message into error when error_capacity > 0, and leaves trace with NaN
// fields. trace is meaningful only when the function returns true.
[[nodiscard]] bool trace_sphere_cuda(double curvature, Vec3 origin,
                                     Vec3 direction, double n, double n_prime,
                                     SphereTrace &trace, char *error,
                                     std::size_t error_capacity) noexcept;

} // namespace sagitta

#endif
