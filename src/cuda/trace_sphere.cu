#include "sagitta/trace_sphere_cuda.hpp"

#include "host_error.hpp"
#include "trace_sphere_gpu.hpp"

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>

#include <cuda_runtime.h>

namespace sagitta {
namespace {

constexpr std::size_t in_size = 9 * sizeof(float);
constexpr std::size_t out_size = sizeof(int) + 10 * sizeof(float);

static_assert(sizeof(sagitta_trace_sphere_in) == in_size);
static_assert(sizeof(sagitta_trace_sphere_out) == out_size);
static_assert(static_cast<int>(TraceStatus::refracted) ==
              SAGITTA_TRACE_REFRACTED);
static_assert(static_cast<int>(TraceStatus::total_internal_reflection) ==
              SAGITTA_TRACE_TIR);
static_assert(static_cast<int>(TraceStatus::miss) == SAGITTA_TRACE_MISS);

__device__ float dot3(float ax, float ay, float az, float bx, float by,
                      float bz) {
  return ax * bx + ay * by + az * bz;
}

// Same algebra as intersect_sphere and refract, evaluated in fp32.
// docs/kernels/trace_sphere.md is the spec.
__global__ void sagitta_trace_sphere_kernel(sagitta_trace_sphere_in in,
                                          sagitta_trace_sphere_out *out) {
  const float c = in.curvature;
  const float ox = in.origin_x;
  const float oy = in.origin_y;
  const float oz = in.origin_z;
  const float dx = in.direction_x;
  const float dy = in.direction_y;
  const float dz = in.direction_z;

  out->status = SAGITTA_TRACE_MISS;
  out->t = 0.0f;
  out->point_x = 0.0f;
  out->point_y = 0.0f;
  out->point_z = 0.0f;
  out->normal_x = 0.0f;
  out->normal_y = 0.0f;
  out->normal_z = 0.0f;
  out->direction_x = 0.0f;
  out->direction_y = 0.0f;
  out->direction_z = 0.0f;

  // c t^2 - 2 b t + f0 = 0
  const float f0 = c * dot3(ox, oy, oz, ox, oy, oz) - 2.0f * oz;
  const float b = dz - c * dot3(ox, oy, oz, dx, dy, dz);
  const float discriminant = b * b - c * f0;
  if (discriminant < 0.0f) {
    return;
  }

  // q takes the sign of b, so b and the root never cancel. The roots are
  // f0/q and q/c; f0/q stays finite as c -> 0.
  const float root = sqrtf(discriminant);
  const float q = b >= 0.0f ? b + root : b - root;
  float candidates[2];
  int count = 0;
  if (q != 0.0f) {
    candidates[count++] = f0 / q;
  }
  if (c != 0.0f) {
    candidates[count++] = q / c;
  }

  bool found = false;
  float t_hit = 0.0f;
  for (int i = 0; i < count; ++i) {
    const float t = candidates[i];
    if (!(t > 0.0f) || (found && t >= t_hit)) {
      continue;
    }
    const float z = oz + t * dz;
    if (1.0f - c * z > 0.0f) {
      found = true;
      t_hit = t;
    }
  }
  if (!found) {
    return;
  }

  const float px = ox + t_hit * dx;
  const float py = oy + t_hit * dy;
  const float pz = oz + t_hit * dz;
  const float nx = -c * px;
  const float ny = -c * py;
  const float nz = 1.0f - c * pz;
  out->t = t_hit;
  out->point_x = px;
  out->point_y = py;
  out->point_z = pz;
  out->normal_x = nx;
  out->normal_y = ny;
  out->normal_z = nz;

  const float mu = in.n / in.n_prime;
  const float cos_i = dot3(dx, dy, dz, nx, ny, nz);
  const float k = 1.0f - mu * mu * (1.0f - cos_i * cos_i);
  if (k < 0.0f) {
    out->status = SAGITTA_TRACE_TIR;
    return;
  }

  const float sign = cos_i >= 0.0f ? 1.0f : -1.0f;
  const float g = sign * sqrtf(k) - mu * cos_i;
  out->status = SAGITTA_TRACE_REFRACTED;
  out->direction_x = mu * dx + g * nx;
  out->direction_y = mu * dy + g * ny;
  out->direction_z = mu * dz + g * nz;
}

SphereTrace nan_trace() noexcept {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const Vec3 nan3{nan, nan, nan};
  return {TraceStatus::miss, nan, nan3, nan3, nan3};
}

bool cuda_ok(cudaError_t err, char *error, std::size_t error_capacity,
             const char *what) noexcept {
  if (err == cudaSuccess) {
    return true;
  }
  const char *text = cudaGetErrorString(err);
  if (text == nullptr) {
    text = what;
  }
  detail::copy_error(error, error_capacity, text);
  return false;
}

bool fill_trace(const sagitta_trace_sphere_out &out, SphereTrace &trace,
                char *error, std::size_t error_capacity) noexcept {
  TraceStatus status = TraceStatus::miss;
  switch (out.status) {
  case SAGITTA_TRACE_REFRACTED:
    status = TraceStatus::refracted;
    break;
  case SAGITTA_TRACE_TIR:
    status = TraceStatus::total_internal_reflection;
    break;
  case SAGITTA_TRACE_MISS:
    status = TraceStatus::miss;
    break;
  default:
    detail::copy_error(error, error_capacity,
                       "cuda status is not refracted, TIR, or miss");
    return false;
  }

  trace.status = status;
  trace.t = static_cast<double>(out.t);
  trace.point = {static_cast<double>(out.point_x),
                 static_cast<double>(out.point_y),
                 static_cast<double>(out.point_z)};
  trace.normal = {static_cast<double>(out.normal_x),
                  static_cast<double>(out.normal_y),
                  static_cast<double>(out.normal_z)};
  trace.direction = {static_cast<double>(out.direction_x),
                     static_cast<double>(out.direction_y),
                     static_cast<double>(out.direction_z)};
  if (status == TraceStatus::miss) {
    trace = nan_trace();
  } else if (status == TraceStatus::total_internal_reflection) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    trace.direction = {nan, nan, nan};
  }
  detail::copy_error(error, error_capacity, "");
  return true;
}

} // namespace

bool cuda_runtime_info(CudaRuntime &info, char *error,
                       std::size_t error_capacity) noexcept {
  info = {};
  if (!cuda_ok(cudaSetDevice(0), error, error_capacity,
               "cudaSetDevice failed")) {
    return false;
  }
  if (!cuda_ok(cudaDriverGetVersion(&info.driver_version), error,
               error_capacity, "cudaDriverGetVersion failed")) {
    return false;
  }
  if (!cuda_ok(cudaRuntimeGetVersion(&info.runtime_version), error,
               error_capacity, "cudaRuntimeGetVersion failed")) {
    return false;
  }
  cudaDeviceProp prop{};
  if (!cuda_ok(cudaGetDeviceProperties(&prop, 0), error, error_capacity,
               "cudaGetDeviceProperties failed")) {
    return false;
  }
  info.capability_major = prop.major;
  info.capability_minor = prop.minor;
  std::snprintf(info.device_name, sizeof info.device_name, "%s", prop.name);
  detail::copy_error(error, error_capacity, "");
  return true;
}

bool trace_sphere_cuda(double curvature, Vec3 origin, Vec3 direction, double n,
                       double n_prime, SphereTrace &trace, char *error,
                       std::size_t error_capacity) noexcept {
  trace = nan_trace();
  if (!cuda_ok(cudaSetDevice(0), error, error_capacity,
               "cudaSetDevice failed")) {
    return false;
  }

  sagitta_trace_sphere_in input{};
  input.curvature = round_to_fp32(curvature);
  input.origin_x = round_to_fp32(origin.x);
  input.origin_y = round_to_fp32(origin.y);
  input.origin_z = round_to_fp32(origin.z);
  input.direction_x = round_to_fp32(direction.x);
  input.direction_y = round_to_fp32(direction.y);
  input.direction_z = round_to_fp32(direction.z);
  input.n = round_to_fp32(n);
  input.n_prime = round_to_fp32(n_prime);

  sagitta_trace_sphere_out *device_out = nullptr;
  if (!cuda_ok(cudaMalloc(&device_out, sizeof(*device_out)), error,
               error_capacity, "cudaMalloc failed")) {
    return false;
  }
  if (!cuda_ok(cudaMemset(device_out, 0, sizeof(*device_out)), error,
               error_capacity, "cudaMemset failed")) {
    cudaFree(device_out);
    return false;
  }

  sagitta_trace_sphere_kernel<<<1, 1>>>(input, device_out);
  if (!cuda_ok(cudaGetLastError(), error, error_capacity,
               "kernel launch failed")) {
    cudaFree(device_out);
    return false;
  }
  if (!cuda_ok(cudaDeviceSynchronize(), error, error_capacity,
               "cudaDeviceSynchronize failed")) {
    cudaFree(device_out);
    return false;
  }

  sagitta_trace_sphere_out out{};
  const cudaError_t copied =
      cudaMemcpy(&out, device_out, sizeof(out), cudaMemcpyDeviceToHost);
  cudaFree(device_out);
  if (!cuda_ok(copied, error, error_capacity, "cudaMemcpy failed")) {
    return false;
  }
  return fill_trace(out, trace, error, error_capacity);
}

} // namespace sagitta
