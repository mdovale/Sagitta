#include <metal_stdlib>

using namespace metal;

#include "trace_sphere_gpu.hpp"

// Same algebra as intersect_sphere and refract, evaluated in fp32.
// docs/kernels/trace_sphere.md is the spec.

static float dot3(float ax, float ay, float az, float bx, float by, float bz) {
  return ax * bx + ay * by + az * bz;
}

kernel void trace_sphere(device const sagitta_trace_sphere_in &in [[buffer(0)]],
                         device sagitta_trace_sphere_out &out [[buffer(1)]],
                         uint gid [[thread_position_in_grid]]) {
  if (gid != 0u) {
    return;
  }

  const float c = in.curvature;
  const float ox = in.origin_x;
  const float oy = in.origin_y;
  const float oz = in.origin_z;
  const float dx = in.direction_x;
  const float dy = in.direction_y;
  const float dz = in.direction_z;

  out.status = SAGITTA_TRACE_MISS;
  out.t = 0.0f;
  out.point_x = 0.0f;
  out.point_y = 0.0f;
  out.point_z = 0.0f;
  out.normal_x = 0.0f;
  out.normal_y = 0.0f;
  out.normal_z = 0.0f;
  out.direction_x = 0.0f;
  out.direction_y = 0.0f;
  out.direction_z = 0.0f;

  // c t^2 - 2 b t + f0 = 0
  const float f0 = c * dot3(ox, oy, oz, ox, oy, oz) - 2.0f * oz;
  const float b = dz - c * dot3(ox, oy, oz, dx, dy, dz);
  const float discriminant = b * b - c * f0;
  if (discriminant < 0.0f) {
    return;
  }

  // q takes the sign of b, so b and the root never cancel. The roots are
  // f0/q and q/c; f0/q stays finite as c -> 0.
  const float root = sqrt(discriminant);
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
  out.t = t_hit;
  out.point_x = px;
  out.point_y = py;
  out.point_z = pz;
  out.normal_x = nx;
  out.normal_y = ny;
  out.normal_z = nz;

  const float mu = in.n / in.n_prime;
  const float cos_i = dot3(dx, dy, dz, nx, ny, nz);
  const float k = 1.0f - mu * mu * (1.0f - cos_i * cos_i);
  if (k < 0.0f) {
    out.status = SAGITTA_TRACE_TIR;
    return;
  }

  const float sign = cos_i >= 0.0f ? 1.0f : -1.0f;
  const float g = sign * sqrt(k) - mu * cos_i;
  out.status = SAGITTA_TRACE_REFRACTED;
  out.direction_x = mu * dx + g * nx;
  out.direction_y = mu * dy + g * ny;
  out.direction_z = mu * dz + g * nz;
}
