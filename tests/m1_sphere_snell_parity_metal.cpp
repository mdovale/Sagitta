// VAL-M1-001 in docs/VALIDATION.md is the spec of this test.

#include "sagitta/trace_sphere_metal.hpp"
#include "sagitta_metal_build_info.hpp"
#include "m1_parity.hpp"

#include <cstdio>
#include <cstdlib>

int main() {
  char device[256];
  char error[512];
  std::printf("VAL-M1-001 m1_sphere_snell_parity_metal\n");
  std::printf("reference: CPU fp64 intersect_sphere and refract, original fp64 "
              "inputs\n");
  std::printf(
      "fp32 rounding: static_cast<float> of each scalar (roundTiesToEven)\n");
  std::printf("residuals: host fp64, from the fp32 inputs promoted back and "
              "the GPU outputs\n");
  std::printf("gpu compiler: %s\n", sagitta_metal_build_info::compiler);
  std::printf("gpu sdk: %s\n", sagitta_metal_build_info::sdk);
  std::printf("floating-point flags: %s\n", sagitta_metal_build_info::fp_flags);
  std::printf("build type: %s\n", sagitta_metal_build_info::build_type);
  std::printf("compile command (metal): %s\n",
              sagitta_metal_build_info::compile_command);
  std::printf("compile command (metallib): %s\n",
              sagitta_metal_build_info::link_command);

  if (!sagitta::metal_device_name(device, sizeof device, error, sizeof error)) {
    std::printf("FAIL: %s\n", error);
    std::printf("result: FAIL, 1 failure(s)\n");
    return EXIT_FAILURE;
  }
  std::printf("gpu device: %s\n", device);

  const int failures = m1_parity::run(
      [&](const m1_parity::SubCase &sc, sagitta::SphereTrace &trace,
          char *launch_error, std::size_t launch_error_capacity) {
        return sagitta::trace_sphere_metal(sc.c, {0.0, sc.y0, m1_parity::z0},
                                         sc.d, sc.n, sc.n_prime, trace,
                                         launch_error, launch_error_capacity);
      });
  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
