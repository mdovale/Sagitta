// VAL-L1-005 in docs/VALIDATION.md is the spec of this test.

#include "sagitta/trace_sphere_metal.hpp"
#include "sagitta_metal_build_info.hpp"
#include "l1_two_surface_fan_parity.hpp"

#include <cstdio>
#include <cstdlib>

int main() {
  char device[256];
  char error[512];
  std::printf("VAL-L1-005 l1_two_surface_fan_parity_metal\n");
  std::printf("reference: CPU fp64 trace_meridional_two_surfaces, original "
              "fp64 fan inputs\n");
  std::printf("gpu trace: trace_sphere, one surface at a time\n");
  std::printf("transfer: host subtracts the thickness from the GPU point and "
              "copies the GPU direction; the direction is not renormalized\n");
  std::printf(
      "fp32 rounding: static_cast<float> of each scalar of the launched "
      "ray (roundTiesToEven)\n");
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

  const int failures = l1_two_surface_fan_parity::run(
      [&](double curvature, sagitta::Vec3 origin, sagitta::Vec3 direction, double n,
          double n_prime, sagitta::SphereTrace &trace, char *launch_error,
          std::size_t launch_error_capacity) {
        return sagitta::trace_sphere_metal(curvature, origin, direction, n,
                                         n_prime, trace, launch_error,
                                         launch_error_capacity);
      });
  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
