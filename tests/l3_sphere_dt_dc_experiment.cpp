// docs/VALIDATION.md, "Probe: l3_sphere_dt_dc_experiment", is the spec of
// this test. The adjoint below is the reverse sweep of the root
// intersect_sphere selects. The central quotients call intersect_sphere.

#include "sagitta/intersect.hpp"
#include "sagitta_l3_sphere_dt_dc_build_info.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>

namespace {

struct SphereCurvatureAdjoint {
  sagitta::IntersectionStatus status;
  double dt_dc;
};

double dot(sagitta::Vec3 a, sagitta::Vec3 b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}

sagitta::Vec3 point_at(sagitta::Vec3 origin, sagitta::Vec3 direction,
                       double t) {
  return {origin.x + t * direction.x, origin.y + t * direction.y,
          origin.z + t * direction.z};
}

// Reverse sweep of the selected root. The seed on t is 1. The seeds on
// the intersection point and the normal are 0. The comparisons that
// select the root are not differentiated.
SphereCurvatureAdjoint
intersect_sphere_dt_dc(double curvature, sagitta::Vec3 origin,
                       sagitta::Vec3 direction) noexcept {
  constexpr double nan = std::numeric_limits<double>::quiet_NaN();
  const SphereCurvatureAdjoint miss{sagitta::IntersectionStatus::miss, nan};

  const double c = curvature;
  const double r2 = dot(origin, origin);
  const double pd = dot(origin, direction);
  const double f0 = c * r2 - 2.0 * origin.z;
  const double b = direction.z - c * pd;
  const double discriminant = b * b - c * f0;
  if (discriminant < 0.0) {
    return miss;
  }

  const double root = std::sqrt(discriminant);
  const double q = b >= 0.0 ? b + root : b - root;
  const double sign = b >= 0.0 ? 1.0 : -1.0;

  enum class SelectedRoot { none, f0_over_q, q_over_c };
  struct Candidate {
    SelectedRoot which;
    double t;
  };
  Candidate candidates[2];
  int count = 0;
  if (q != 0.0) {
    candidates[count++] = {SelectedRoot::f0_over_q, f0 / q};
  }
  if (c != 0.0) {
    candidates[count++] = {SelectedRoot::q_over_c, q / c};
  }

  SelectedRoot selected = SelectedRoot::none;
  double t_hit = 0.0;
  for (int i = 0; i < count; ++i) {
    const double t = candidates[i].t;
    if (!(t > 0.0) || (selected != SelectedRoot::none && t >= t_hit)) {
      continue;
    }
    if (1.0 - c * point_at(origin, direction, t).z > 0.0) {
      selected = candidates[i].which;
      t_hit = t;
    }
  }
  if (selected == SelectedRoot::none) {
    return miss;
  }

  double c_bar = 0.0;
  double f0_bar = 0.0;
  double b_bar = 0.0;
  double q_bar = 0.0;
  if (selected == SelectedRoot::f0_over_q) {
    // t = f0 / q
    f0_bar = 1.0 / q;
    q_bar = -f0 / (q * q);
  } else {
    // t = q / c
    q_bar = 1.0 / c;
    c_bar = -q / (c * c);
  }

  // q = b + sign * root, and sign is locally constant.
  b_bar = q_bar;
  const double root_bar = q_bar * sign;

  // root = sqrt(discriminant)
  const double discriminant_bar = root_bar / (2.0 * root);

  // discriminant = b * b - c * f0
  b_bar += 2.0 * b * discriminant_bar;
  c_bar += -f0 * discriminant_bar;
  f0_bar += -c * discriminant_bar;

  // b = direction.z - c * pd
  c_bar += -pd * b_bar;

  // f0 = c * r2 - 2 * origin.z
  c_bar += r2 * f0_bar;

  return {sagitta::IntersectionStatus::hit, c_bar};
}

} // namespace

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
  const SphereCurvatureAdjoint adjoint =
      intersect_sphere_dt_dc(curvature, origin, direction);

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
