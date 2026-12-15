// VAL-L1-005 in docs/VALIDATION.md is the spec of this test.

#include "sagitta/trace_sphere_cuda.hpp"
#include "sagitta_cuda_build_info.hpp"
#include "l1_two_surface_fan_parity.hpp"

#include <cstdio>
#include <cstdlib>

namespace {

void print_cuda_version(const char *label, int version) {
  const int major = version / 1000;
  const int minor = (version % 1000) / 10;
  std::printf("%s: %d.%d (raw %d)\n", label, major, minor, version);
}

} // namespace

int main() {
  char error[512];
  std::printf("VAL-L1-005 l1_two_surface_fan_parity_cuda\n");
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
  std::printf("gpu compiler: %s\n", sagitta_cuda_build_info::compiler);
  std::printf("gpu compiler path: %s\n", sagitta_cuda_build_info::sdk);
  std::printf("floating-point flags: %s\n", sagitta_cuda_build_info::fp_flags);
  std::printf("build type: %s\n", sagitta_cuda_build_info::build_type);

  sagitta::CudaRuntime info{};
  if (!sagitta::cuda_runtime_info(info, error, sizeof error)) {
    std::printf("FAIL: %s\n", error);
    std::printf("result: FAIL, 1 failure(s)\n");
    return EXIT_FAILURE;
  }
  print_cuda_version("gpu driver", info.driver_version);
  print_cuda_version("gpu runtime", info.runtime_version);
  std::printf("gpu device: %s, compute capability %d.%d\n", info.device_name,
              info.capability_major, info.capability_minor);

  const int failures = l1_two_surface_fan_parity::run(
      [&](double curvature, sagitta::Vec3 origin, sagitta::Vec3 direction, double n,
          double n_prime, sagitta::SphereTrace &trace, char *launch_error,
          std::size_t launch_error_capacity) {
        return sagitta::trace_sphere_cuda(curvature, origin, direction, n,
                                        n_prime, trace, launch_error,
                                        launch_error_capacity);
      });
  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
