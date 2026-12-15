// VAL-L1-003 in docs/VALIDATION.md is the spec of this test. The expected
// traces are the VAL-M0-001 closed forms, evaluated here on the closed-form
// ray. They are not the library's ray.

#include "sagitta/transfer.hpp"
#include "sagitta_l1_two_surface_build_info.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <string_view>

namespace {

using sagitta::Vec3;

constexpr double nan = std::numeric_limits<double>::quiet_NaN();
constexpr Vec3 nan3{nan, nan, nan};
constexpr Vec3 axis{0.0, 0.0, 1.0};

enum class Status { refracted, tir, miss, not_traced };

const char *to_string(Status status) {
  switch (status) {
  case Status::refracted:
    return "refracted";
  case Status::tir:
    return "TIR";
  case Status::miss:
    return "miss";
  case Status::not_traced:
    return "not traced";
  }
  return "unknown";
}

bool is_hit(Status status) {
  return status == Status::refracted || status == Status::tir;
}

struct Sample {
  char id;
  const char *name;
  double pupil_radius_mm;
  double thickness_mm;
  Status first;
  Status second;
};

struct ExpectedTrace {
  Status status;
  double t;
  Vec3 point;
  Vec3 normal;
  Vec3 direction;
};

constexpr ExpectedTrace expected_miss{Status::miss, nan, nan3, nan3, nan3};

ExpectedTrace axis_parallel(double curvature, double y0, double z0, double mu) {
  const double a = 1.0 - curvature * curvature * y0 * y0;
  if (a <= 0.0) {
    return expected_miss;
  }
  const double s = std::sqrt(a);
  const double z_s = curvature * y0 * y0 / (1.0 + s);
  const double t = z_s - z0;
  if (t <= 0.0) {
    return expected_miss;
  }
  const Vec3 point{0.0, y0, z_s};
  const Vec3 normal{0.0, -curvature * y0, s};
  const double k = 1.0 - mu * mu * curvature * curvature * y0 * y0;
  if (k < 0.0) {
    return {Status::tir, t, point, normal, nan3};
  }
  const double g = std::sqrt(k) - mu * s;
  return {Status::refracted,
          t,
          point,
          normal,
          {0.0, -curvature * y0 * g, mu + s * g}};
}

// VAL-M0-001 plane, in the frame whose vertex is the plane. z0 >= 0 or
// N <= 0 leaves no forward hit.
ExpectedTrace plane(double y0, double z0, double m, double n_dir, double mu) {
  if (!(n_dir > 0.0) || !(z0 < 0.0)) {
    return expected_miss;
  }
  const double t = -z0 / n_dir;
  if (!(t > 0.0)) {
    return expected_miss;
  }
  const Vec3 point{0.0, y0 + t * m, 0.0};
  const Vec3 normal{0.0, 0.0, 1.0};
  const double k = 1.0 - mu * mu * m * m;
  if (k < 0.0) {
    return {Status::tir, t, point, normal, nan3};
  }
  return {Status::refracted, t, point, normal, {0.0, mu * m, std::sqrt(k)}};
}

Status from_intersection(sagitta::IntersectionStatus intersection,
                         sagitta::RefractionStatus refraction) {
  if (intersection == sagitta::IntersectionStatus::miss) {
    return Status::miss;
  }
  if (refraction == sagitta::RefractionStatus::total_internal_reflection) {
    return Status::tir;
  }
  return Status::refracted;
}

double max_abs_diff(Vec3 a, Vec3 b) {
  return std::max(
      {std::abs(a.x - b.x), std::abs(a.y - b.y), std::abs(a.z - b.z)});
}

double norm(Vec3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

Vec3 cross(Vec3 a, Vec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

// VAL-L1-001 tolerances, accepted 2026-12-12, including the VAL-L1-003
// transfer rows. Changing one requires the maintainer. Lengths are in mm.
constexpr double u = std::numeric_limits<double>::epsilon() / 2.0;
constexpr double tol_length = 8.0 * u * 64.0;
constexpr double tol_unit = 8.0 * u;
constexpr double tol_snell = 8.0 * u * 2.0;
constexpr double tol_exact = 0.0;

bool report(const char *label, double value, double tolerance) {
  std::printf("  %-42s %.9e  (tolerance %.3e)\n", label, value, tolerance);
  if (!std::isfinite(value)) {
    std::printf("  FAIL: %s is not finite\n", label);
    return false;
  }
  if (value > tolerance) {
    std::printf("  FAIL: %s exceeds its tolerance\n", label);
    return false;
  }
  return true;
}

bool report_nan(const char *label, double value) {
  std::printf("  %-42s %s\n", label, std::isnan(value) ? "nan" : "not nan");
  if (!std::isnan(value)) {
    std::printf("  FAIL: %s is not nan\n", label);
    return false;
  }
  return true;
}

bool report_nan3(const char *label, Vec3 value) {
  char component[64];
  bool ok = true;
  std::snprintf(component, sizeof(component), "%s x", label);
  ok &= report_nan(component, value.x);
  std::snprintf(component, sizeof(component), "%s y", label);
  ok &= report_nan(component, value.y);
  std::snprintf(component, sizeof(component), "%s z", label);
  ok &= report_nan(component, value.z);
  return ok;
}

std::array<Sample, 3> make_samples() {
  return {{
      {'A', "height", 10.0, 10.0, Status::refracted, Status::refracted},
      {'B', "short", 10.0, 0.5, Status::refracted, Status::miss},
      {'C', "miss", 60.0, 10.0, Status::miss, Status::not_traced},
  }};
}

bool report_hit(const char *prefix, double curvature, Vec3 origin,
                Vec3 direction, double t, Vec3 point, Vec3 normal,
                const ExpectedTrace &expected) {
  const Vec3 on_line{origin.x + t * direction.x, origin.y + t * direction.y,
                     origin.z + t * direction.z};
  char label[64];
  bool ok = true;
  std::snprintf(label, sizeof(label), "%s |t - t_exp| (mm)", prefix);
  ok &= report(label, std::abs(t - expected.t), tol_length);
  std::snprintf(label, sizeof(label), "%s max|P - P_exp| (mm)", prefix);
  ok &= report(label, max_abs_diff(point, expected.point), tol_length);
  std::snprintf(label, sizeof(label), "%s max|n_hat - n_hat_exp|", prefix);
  ok &= report(label, max_abs_diff(normal, expected.normal), tol_unit);
  std::snprintf(label, sizeof(label), "%s |F(P)| (mm)", prefix);
  ok &= report(label,
               std::abs(curvature * (point.x * point.x + point.y * point.y +
                                     point.z * point.z) -
                        2.0 * point.z),
               tol_length);
  std::snprintf(label, sizeof(label), "%s |P - (P0 + t d)| (mm)", prefix);
  ok &= report(
      label,
      norm({point.x - on_line.x, point.y - on_line.y, point.z - on_line.z}),
      tol_length);
  std::snprintf(label, sizeof(label), "%s |P_x| (mm)", prefix);
  ok &= report(label, std::abs(point.x), tol_exact);
  return ok;
}

bool report_refracted(const char *prefix, Vec3 direction, Vec3 normal, Vec3 out,
                      double n, double n_prime, const ExpectedTrace &expected) {
  char label[80];
  bool ok = true;
  std::snprintf(label, sizeof(label), "%s max|d' - d'_exp|", prefix);
  ok &= report(label, max_abs_diff(out, expected.direction), tol_unit);
  std::snprintf(label, sizeof(label), "%s abs(|d'| - 1)", prefix);
  ok &= report(label, std::abs(norm(out) - 1.0), tol_unit);
  std::snprintf(label, sizeof(label), "%s Snell residual", prefix);
  ok &= report(label,
               std::abs(n * norm(cross(direction, normal)) -
                        n_prime * norm(cross(out, normal))),
               tol_snell);
  std::snprintf(label, sizeof(label), "%s |d'_x|", prefix);
  ok &= report(label, std::abs(out.x), tol_exact);
  return ok;
}

} // namespace

int main() {
  int failures = 0;
  std::string reported;
  constexpr double field_deg = 0.0;
  constexpr double pupil_z_mm = -10.0;
  constexpr double pupil_y = 1.0;
  constexpr double curvature = 1.0 / 50.0;
  constexpr double curvature_2 = 0.0;
  constexpr double n = 1.0;
  constexpr double n_prime = 1.5;
  constexpr double n_after = 1.0;

  std::printf("VAL-L1-003 l1_two_surface_ray_analytic\n");
  std::printf("compiler: %s %s\n", sagitta_build_info::compiler_id,
              sagitta_build_info::compiler_version);
  std::printf("build type: %s\n", sagitta_build_info::build_type);
  std::printf("compile commands: as recorded in compile_commands.json, "
              "without dependency-file options\n");
  for (const auto &entry : sagitta_build_info::compile_commands) {
    std::printf("compile command (%s): %s\n", entry.source, entry.command);
  }

  for (const Sample &sample : make_samples()) {
    reported += sample.id;
    const double y0 = pupil_y * sample.pupil_radius_mm;
    const sagitta::TwoSurfaceTrace got = sagitta::trace_meridional_two_surfaces(
        field_deg, pupil_y, sample.pupil_radius_mm, pupil_z_mm, curvature, n,
        n_prime, sample.thickness_mm, curvature_2, n_after);
    const Status first = from_intersection(got.first.intersection.status,
                                           got.first.refraction.status);
    const ExpectedTrace first_exp =
        axis_parallel(curvature, y0, pupil_z_mm, n / n_prime);

    std::printf("sub-case %c (%s): surface 1 expected %s, returned %s\n",
                sample.id, sample.name, to_string(sample.first),
                to_string(first));
    if (first != sample.first || first_exp.status != sample.first) {
      std::printf("  FAIL: surface 1 status mismatch\n");
      ++failures;
    }

    bool ok = true;
    const Vec3 origin_exp{0.0, y0, pupil_z_mm};
    ok &= report("|P0_x| (mm)", std::abs(got.first.ray.origin.x), tol_exact);
    ok &= report("|P0_y - Py rho| (mm)",
                 std::abs(got.first.ray.origin.y - origin_exp.y), tol_exact);
    ok &= report("|P0_z - z_p| (mm)",
                 std::abs(got.first.ray.origin.z - origin_exp.z), tol_exact);
    ok &= report("max|d - d_exp|", max_abs_diff(got.first.ray.direction, axis),
                 tol_unit);
    ok &= report("abs(|d| - 1)", std::abs(norm(got.first.ray.direction) - 1.0),
                 tol_unit);

    if (is_hit(sample.first) && is_hit(first)) {
      ok &= report_hit("s1", curvature, got.first.ray.origin,
                       got.first.ray.direction, got.first.intersection.t,
                       got.first.intersection.point,
                       got.first.intersection.normal, first_exp);
    }
    if (sample.first == Status::refracted && first == Status::refracted) {
      ok &= report_refracted(
          "s1", got.first.ray.direction, got.first.intersection.normal,
          got.first.refraction.direction, n, n_prime, first_exp);
    }

    std::printf("  surface 2 expected %s\n", to_string(sample.second));
    if (sample.second == Status::not_traced) {
      ok &= report_nan3("transferred origin", got.at_second.origin);
      ok &= report_nan3("transferred direction", got.at_second.direction);
      ok &= report_nan("s2 t", got.second_intersection.t);
      ok &= report_nan3("s2 P", got.second_intersection.point);
      ok &= report_nan3("s2 n_hat", got.second_intersection.normal);
      ok &= report_nan3("s2 d'", got.second_refraction.direction);
    } else {
      const Status second = from_intersection(got.second_intersection.status,
                                              got.second_refraction.status);
      std::printf("  surface 2 returned %s\n", to_string(second));
      const Vec3 transferred_point{first_exp.point.x, first_exp.point.y,
                                   first_exp.point.z - sample.thickness_mm};
      const Vec3 &transferred_direction = first_exp.direction;
      const ExpectedTrace second_exp = plane(
          transferred_point.y, transferred_point.z, transferred_direction.y,
          transferred_direction.z, n_prime / n_after);
      if (second != sample.second || second_exp.status != sample.second) {
        std::printf("  FAIL: surface 2 status mismatch\n");
        ++failures;
      }
      ok &= report("|transferred x - P_x| (mm)",
                   std::abs(got.at_second.origin.x - transferred_point.x),
                   tol_exact);
      ok &= report("|transferred y - P_y| (mm)",
                   std::abs(got.at_second.origin.y - transferred_point.y),
                   tol_length);
      ok &= report("|transferred z - (P_z - tau)| (mm)",
                   std::abs(got.at_second.origin.z - transferred_point.z),
                   tol_length);
      ok &= report("max|transferred d - d'|",
                   max_abs_diff(got.at_second.direction, transferred_direction),
                   tol_unit);
      if (is_hit(sample.second) && is_hit(second)) {
        ok &= report_hit("s2", curvature_2, got.at_second.origin,
                         got.at_second.direction, got.second_intersection.t,
                         got.second_intersection.point,
                         got.second_intersection.normal, second_exp);
        ok &= report_refracted(
            "s2", got.at_second.direction, got.second_intersection.normal,
            got.second_refraction.direction, n_prime, n_after, second_exp);
      }
      if (sample.second == Status::miss && second == Status::miss) {
        ok &= report_nan("s2 t", got.second_intersection.t);
        ok &= report_nan3("s2 P", got.second_intersection.point);
        ok &= report_nan3("s2 n_hat", got.second_intersection.normal);
        ok &= report_nan3("s2 d'", got.second_refraction.direction);
      }
    }
    if (!ok) {
      ++failures;
    }
  }

  for (const char id : std::string_view{"ABC"}) {
    if (reported.find(id) == std::string::npos) {
      std::printf("FAIL: sub-case %c missing\n", id);
      ++failures;
    }
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
