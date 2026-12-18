// docs/VALIDATION.md, "Probe: l3_sphere_dt_dc_experiment", is the spec of
// this test. The adjoint is intersect_sphere_dt_dc. The central
// quotients call intersect_sphere.

#include "sagitta/intersect.hpp"
#include "sagitta/intersect_adjoint.hpp"
#include "sagitta_l3_sphere_dt_dc_build_info.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>

int main() {
  int failures = 0;
  std::string output;
  const auto emit = [&](const char *line) {
    std::fputs(line, stdout);
    output += line;
  };

  std::printf("l3_sphere_dt_dc_experiment\n");
  std::printf("compiler: %s %s\n", sagitta_build_info::compiler_id,
              sagitta_build_info::compiler_version);
  std::printf("build type: %s\n", sagitta_build_info::build_type);
  std::printf("compile commands: as recorded in compile_commands.json, "
              "without dependency-file options\n");
  for (const auto &entry : sagitta_build_info::compile_commands) {
    std::printf("compile command (%s): %s\n", entry.source, entry.command);
  }

  const double curvature = 1.0 / 50.0;
  const sagitta::Vec3 origin{0.0, 10.0, -10.0};
  const sagitta::Vec3 direction{0.0, 0.0, 1.0};
  const sagitta::SphereCurvatureAdjoint adjoint =
      sagitta::intersect_sphere_dt_dc(curvature, origin, direction);

  char line[768];
  std::snprintf(line, sizeof(line), "dt_dc %.17g\n", adjoint.dt_dc);
  emit(line);

  const int steps[] = {8, 12, 16};
  double abs_diff[3] = {};
  for (int i = 0; i < 3; ++i) {
    const int k = steps[i];
    const double h = curvature * std::ldexp(1.0, -k);
    const sagitta::Intersection plus =
        sagitta::intersect_sphere(curvature + h, origin, direction);
    const sagitta::Intersection minus =
        sagitta::intersect_sphere(curvature - h, origin, direction);
    const bool hits = plus.status == sagitta::IntersectionStatus::hit &&
                      minus.status == sagitta::IntersectionStatus::hit;
    const bool finite_t = std::isfinite(plus.t) && std::isfinite(minus.t);
    const double qk = (hits && finite_t)
                          ? (plus.t - minus.t) / (2.0 * h)
                          : std::numeric_limits<double>::quiet_NaN();
    abs_diff[i] = std::fabs(adjoint.dt_dc - qk);
    std::snprintf(line, sizeof(line),
                  "k %d h %.17g q_k %.17g |dt_dc - q_k| %.17g\n", k, h, qk,
                  abs_diff[i]);
    emit(line);

    if (!hits) {
      std::printf("FAIL: k %d perturbed status is not hit\n", k);
      ++failures;
    }
    if (!finite_t) {
      std::printf("FAIL: k %d perturbed t is not finite\n", k);
      ++failures;
    }
    if (!std::isfinite(qk)) {
      std::printf("FAIL: k %d q_k is not finite\n", k);
      ++failures;
    }
    if (!(qk > 0.0)) {
      std::printf("FAIL: k %d q_k is not greater than 0\n", k);
      ++failures;
    }
    if (!std::isfinite(abs_diff[i])) {
      std::printf("FAIL: k %d |dt_dc - q_k| is not finite\n", k);
      ++failures;
    }
  }

  if (adjoint.status != sagitta::IntersectionStatus::hit) {
    std::printf("FAIL: adjoint status is not hit\n");
    ++failures;
  }
  if (!std::isfinite(adjoint.dt_dc)) {
    std::printf("FAIL: dt_dc is not finite\n");
    ++failures;
  }
  if (!(adjoint.dt_dc > 0.0)) {
    std::printf("FAIL: dt_dc is not greater than 0\n");
    ++failures;
  }
  if (!(abs_diff[1] < abs_diff[0])) {
    std::printf("FAIL: |dt_dc - q_12| is not less than |dt_dc - q_8|\n");
    ++failures;
  }
  if (!(abs_diff[2] < abs_diff[1])) {
    std::printf("FAIL: |dt_dc - q_16| is not less than |dt_dc - q_12|\n");
    ++failures;
  }

  const char *required[] = {"dt_dc ", "k 8 ", "k 12 ", "k 16 "};
  for (const char *token : required) {
    if (output.find(token) == std::string::npos) {
      std::printf("FAIL: missing sample line %s\n", token);
      ++failures;
    }
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
