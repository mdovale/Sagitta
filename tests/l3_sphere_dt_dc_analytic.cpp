// VAL-L3-001 in docs/VALIDATION.md is the spec of this test.
// dt_formula is this file's own evaluation of y0^2 / (s (1 + s)).
// It does not call intersect_sphere_dt_dc. dt_diff is a central
// quotient of intersect_sphere.

#include "sagitta/intersect.hpp"
#include "sagitta/intersect_adjoint.hpp"
#include "sagitta_l3_sphere_dt_dc_analytic_build_info.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>

namespace {

const char *status_name(sagitta::IntersectionStatus status) {
  switch (status) {
  case sagitta::IntersectionStatus::hit:
    return "hit";
  case sagitta::IntersectionStatus::miss:
    return "miss";
  }
  return "unknown";
}

} // namespace

int main() {
  int failures = 0;
  std::string output;
  const auto emit = [&](const char *line) {
    std::fputs(line, stdout);
    output += line;
  };

  std::printf("VAL-L3-001 l3_sphere_dt_dc_analytic\n");
  std::printf("compiler: %s %s\n", sagitta_build_info::compiler_id,
              sagitta_build_info::compiler_version);
  std::printf("build type: %s\n", sagitta_build_info::build_type);
  std::printf("compile commands: as recorded in compile_commands.json, "
              "without dependency-file options\n");
  for (const auto &entry : sagitta_build_info::compile_commands) {
    std::printf("compile command (%s): %s\n", entry.source, entry.command);
  }

  const double curvature = 1.0 / 50.0;
  const double y0 = 10.0;
  const sagitta::Vec3 origin{0.0, y0, -10.0};
  const sagitta::Vec3 direction{0.0, 0.0, 1.0};

  const sagitta::SphereCurvatureAdjoint adjoint =
      sagitta::intersect_sphere_dt_dc(curvature, origin, direction);
  const sagitta::Intersection hit =
      sagitta::intersect_sphere(curvature, origin, direction);

  const double s = std::sqrt(1.0 - curvature * curvature * y0 * y0);
  const double dt_formula = (y0 * y0) / (s * (1.0 + s));

  const double h = curvature * std::ldexp(1.0, -16);
  const sagitta::Intersection plus =
      sagitta::intersect_sphere(curvature + h, origin, direction);
  const sagitta::Intersection minus =
      sagitta::intersect_sphere(curvature - h, origin, direction);
  const bool perturbed_hits = plus.status == sagitta::IntersectionStatus::hit &&
                              minus.status == sagitta::IntersectionStatus::hit;
  const bool perturbed_finite = std::isfinite(plus.t) && std::isfinite(minus.t);
  const double dt_diff = (perturbed_hits && perturbed_finite)
                             ? (plus.t - minus.t) / (2.0 * h)
                             : std::numeric_limits<double>::quiet_NaN();

  const double formula_diff = std::fabs(adjoint.dt_dc - dt_formula);
  const double diff_diff = std::fabs(adjoint.dt_dc - dt_diff);
  const char *status = status_name(adjoint.status);

  char line[768];
  std::snprintf(line, sizeof(line),
                "sample A status %s t %.17g dt_dc %.17g dt_formula %.17g "
                "dt_diff %.17g\n",
                status, hit.t, adjoint.dt_dc, dt_formula, dt_diff);
  emit(line);
  std::snprintf(line, sizeof(line),
                "|dt_dc - dt_formula| %.17g (tolerance to be set by "
                "measurement)\n",
                formula_diff);
  emit(line);
  std::snprintf(
      line, sizeof(line),
      "|dt_dc - dt_diff| %.17g (tolerance to be set by measurement)\n",
      diff_diff);
  emit(line);

  if (output.find("sample A status") == std::string::npos) {
    std::printf("FAIL: missing sample line\n");
    ++failures;
  }
  if (adjoint.status != sagitta::IntersectionStatus::hit) {
    std::printf("FAIL: status is %s\n", status);
    ++failures;
  }
  if (!std::isfinite(hit.t)) {
    std::printf("FAIL: t is not finite\n");
    ++failures;
  }
  if (!std::isfinite(adjoint.dt_dc)) {
    std::printf("FAIL: dt_dc is not finite\n");
    ++failures;
  }
  if (!std::isfinite(dt_formula)) {
    std::printf("FAIL: dt_formula is not finite\n");
    ++failures;
  }
  if (!std::isfinite(dt_diff)) {
    std::printf("FAIL: dt_diff is not finite\n");
    ++failures;
  }
  if (!std::isfinite(formula_diff)) {
    std::printf("FAIL: |dt_dc - dt_formula| is not finite\n");
    ++failures;
  }
  if (!std::isfinite(diff_diff)) {
    std::printf("FAIL: |dt_dc - dt_diff| is not finite\n");
    ++failures;
  }
  if (!perturbed_hits) {
    std::printf("FAIL: a perturbed call is not a hit\n");
    ++failures;
  }
  if (!perturbed_finite) {
    std::printf("FAIL: a perturbed t is not finite\n");
    ++failures;
  }
  if (!(adjoint.dt_dc > 0.0)) {
    std::printf("FAIL: dt_dc is not greater than 0\n");
    ++failures;
  }
  if (!(dt_formula > 0.0)) {
    std::printf("FAIL: dt_formula is not greater than 0\n");
    ++failures;
  }
  if (!(dt_diff > 0.0)) {
    std::printf("FAIL: dt_diff is not greater than 0\n");
    ++failures;
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
