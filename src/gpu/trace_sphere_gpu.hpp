#ifndef SAGITTA_TRACE_SPHERE_GPU_HPP
#define SAGITTA_TRACE_SPHERE_GPU_HPP

// Plain layout included by the host, the Metal kernel, and the CUDA kernel.
// The kernels do not share their math through this header. No C++ standard
// library: Metal cannot include it.

enum { SAGITTA_TRACE_REFRACTED = 0, SAGITTA_TRACE_TIR = 1, SAGITTA_TRACE_MISS = 2 };

struct sagitta_trace_sphere_in {
  float curvature;
  float origin_x;
  float origin_y;
  float origin_z;
  float direction_x;
  float direction_y;
  float direction_z;
  float n;
  float n_prime;
};

struct sagitta_trace_sphere_out {
  int status;
  float t;
  float point_x;
  float point_y;
  float point_z;
  float normal_x;
  float normal_y;
  float normal_z;
  float direction_x;
  float direction_y;
  float direction_z;
};

#endif
