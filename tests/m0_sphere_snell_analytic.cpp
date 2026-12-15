// VAL-M0-001 in docs/VALIDATION.md is the spec of this test. Expected values
// come from the closed forms there, computed here without library code.

#include "sagitta/intersect.hpp"
#include "sagitta/refract.hpp"
#include "sagitta_build_info.hpp"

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

constexpr double z0 = -10.0;
constexpr double r_c = 50.0;
constexpr Vec3 centre_c{0.0, 0.0, 50.0};

enum class Status { refracted, tir, miss };

const char *to_string(Status status) {
  switch (status) {
  case Status::refracted:
    return "refracted";
  case Status::tir:
    return "TIR";
  case Status::miss:
    return "miss";
  }
  return "unknown";
}

bool is_hit(Status status) { return status != Status::miss; }

enum class Form { axis_parallel, centre_aimed, plane };

struct SubCase {
  char id;
  const char *name;
  double c;
  double y0;
  Vec3 d;
  double n;
  double n_prime;
  Status status;
  Form form;
};

double centre_distance(double y0) {
  const double v_y = centre_c.y - y0;
  const double v_z = centre_c.z - z0;
  return std::sqrt(v_y * v_y + v_z * v_z);
}

Vec3 centre_aimed_direction(double y0) {
  const double norm = centre_distance(y0);
  return {(centre_c.x - 0.0) / norm, (centre_c.y - y0) / norm,
          (centre_c.z - z0) / norm};
}

std::array<SubCase, 7> make_sub_cases() {
  constexpr Vec3 axis{0.0, 0.0, 1.0};
  return {{
      {'A', "convex", 1.0 / 50.0, 10.0, axis, 1.0, 1.5, Status::refracted,
       Form::axis_parallel},
      {'B', "concave", -1.0 / 50.0, 10.0, axis, 1.0, 1.5, Status::refracted,
       Form::axis_parallel},
      {'C', "centre-aimed", 1.0 / 50.0, 10.0, centre_aimed_direction(10.0), 1.0,
       1.5, Status::refracted, Form::centre_aimed},
      {'D',
       "plane",
       0.0,
       10.0,
       {0.0, 0.6, 0.8},
       1.0,
       1.5,
       Status::refracted,
       Form::plane},
      {'E', "TIR", 1.0 / 50.0, 40.0, axis, 1.5, 1.0, Status::tir,
       Form::axis_parallel},
      {'F', "miss", 1.0 / 50.0, 60.0, axis, 1.0, 1.5, Status::miss,
       Form::axis_parallel},
      {'G', "small curvature", 1e-8, 10.0, axis, 1.0, 1.5, Status::refracted,
       Form::axis_parallel},
  }};
}

struct Expected {
  Status status;
  double t;
  Vec3 point;
  Vec3 normal;
  Vec3 refracted;
};

constexpr Expected expected_miss{Status::miss, nan, nan3, nan3, nan3};

Expected axis_parallel(double c, double y0, double mu) {
  const double a = 1.0 - c * c * y0 * y0;
  if (a <= 0.0) {
    return expected_miss;
  }
  const double s = std::sqrt(a);
  const double z_s = c * y0 * y0 / (1.0 + s);
  const double t = z_s - z0;
  if (t <= 0.0) {
    return expected_miss;
  }
  const Vec3 point{0.0, y0, z_s};
  const Vec3 normal{0.0, -c * y0, s};
  const double k = 1.0 - mu * mu * c * c * y0 * y0;
  if (k < 0.0) {
    return {Status::tir, t, point, normal, nan3};
  }
  const double g = std::sqrt(k) - mu * s;
  return {Status::refracted, t, point, normal, {0.0, -c * y0 * g, mu + s * g}};
}

Expected centre_aimed(double y0, Vec3 d) {
  return {
      Status::refracted,
      centre_distance(y0) - r_c,
      {centre_c.x - r_c * d.x, centre_c.y - r_c * d.y, centre_c.z - r_c * d.z},
      d,
      d};
}

Expected plane(double y0, Vec3 d, double mu) {
  const double t = -z0 / d.z;
  const Vec3 point{0.0, y0 + t * d.y, 0.0};
  const Vec3 normal{0.0, 0.0, 1.0};
  const double k = 1.0 - mu * mu * d.y * d.y;
  if (k < 0.0) {
    return {Status::tir, t, point, normal, nan3};
  }
  return {Status::refracted, t, point, normal, {0.0, mu * d.y, std::sqrt(k)}};
}

Expected closed_form(const SubCase &sc) {
  const double mu = sc.n / sc.n_prime;
  switch (sc.form) {
  case Form::axis_parallel:
    return axis_parallel(sc.c, sc.y0, mu);
  case Form::centre_aimed:
    return centre_aimed(sc.y0, sc.d);
  case Form::plane:
    return plane(sc.y0, sc.d, mu);
  }
  return expected_miss;
}

struct Returned {
  Status status;
  sagitta::Intersection intersection;
  Vec3 refracted;
};

Returned trace(const SubCase &sc) {
  const sagitta::Intersection hit =
      sagitta::intersect_sphere(sc.c, {0.0, sc.y0, z0}, sc.d);
  if (hit.status == sagitta::IntersectionStatus::miss) {
    return {Status::miss, hit, nan3};
  }
  const sagitta::Refraction out =
      sagitta::refract(sc.d, hit.normal, sc.n, sc.n_prime);
  if (out.status == sagitta::RefractionStatus::total_internal_reflection) {
    return {Status::tir, hit, nan3};
  }
  return {Status::refracted, hit, out.direction};
}

double max_abs_diff(Vec3 a, Vec3 b) {
  return std::max(
      {std::abs(a.x - b.x), std::abs(a.y - b.y), std::abs(a.z - b.z)});
}

double norm(Vec3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

Vec3 cross(Vec3 a, Vec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

// VAL-M0-001 tolerances, 8 u S with u = 2^-53. Changing one requires the
// maintainer.
constexpr double u = std::numeric_limits<double>::epsilon() / 2.0;
constexpr double tol_length = 8.0 * u * 64.0; // mm
constexpr double tol_unit = 8.0 * u;
constexpr double tol_snell = 8.0 * u * 2.0;
constexpr double tol_exact = 0.0;

// Prints one error and checks VAL-M0-001 conditions 3 and 4.
bool report(const char *label, double value, double tolerance) {
  std::printf("  %-34s %.3e  (tolerance %.3e)\n", label, value, tolerance);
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

} // namespace

int main() {
  int failures = 0;
  std::string reported;

  std::printf("VAL-M0-001 m0_sphere_snell_analytic\n");
  std::printf("compiler: %s %s\n", sagitta_build_info::compiler_id,
              sagitta_build_info::compiler_version);
  std::printf("build type: %s\n", sagitta_build_info::build_type);
  std::printf("compile commands: as recorded in compile_commands.json, "
              "without dependency-file options\n");
  for (const auto &entry : sagitta_build_info::compile_commands) {
    std::printf("compile command (%s): %s\n", entry.source, entry.command);
  }

  for (const SubCase &sc : make_sub_cases()) {
    reported += sc.id;
    const Expected expected = closed_form(sc);
    const Returned got = trace(sc);

    std::printf("sub-case %c (%s): expected %s, returned %s\n", sc.id, sc.name,
                to_string(sc.status), to_string(got.status));

    if (expected.status != sc.status) {
      std::printf("  FAIL: closed form gives %s\n", to_string(expected.status));
      ++failures;
      continue;
    }
    if (got.status != sc.status) {
      std::printf("  FAIL: status mismatch\n");
      ++failures;
    }

    // Residuals use only returned values and inputs, not the closed forms.
    bool ok = true;
    if (is_hit(sc.status) && is_hit(got.status)) {
      const sagitta::Intersection &hit = got.intersection;
      const Vec3 p = hit.point;
      const Vec3 on_line{0.0 + hit.t * sc.d.x, sc.y0 + hit.t * sc.d.y,
                         z0 + hit.t * sc.d.z};
      ok &=
          report("|t - t_exp| (mm)", std::abs(hit.t - expected.t), tol_length);
      ok &= report("max|P - P_exp| (mm)", max_abs_diff(p, expected.point),
                   tol_length);
      ok &= report("max|n_hat - n_hat_exp|",
                   max_abs_diff(hit.normal, expected.normal), tol_unit);
      ok &= report(
          "|F(P)| (mm)",
          std::abs(sc.c * (p.x * p.x + p.y * p.y + p.z * p.z) - 2.0 * p.z),
          tol_length);
      ok &= report("|P - (P0 + t d)| (mm)",
                   norm({p.x - on_line.x, p.y - on_line.y, p.z - on_line.z}),
                   tol_length);
      ok &= report("|P_x| (mm)", std::abs(p.x), tol_exact);
    }
    if (sc.status == Status::refracted && got.status == Status::refracted) {
      const Vec3 d_out = got.refracted;
      const Vec3 n_hat = got.intersection.normal;
      ok &= report("max|d' - d'_exp|", max_abs_diff(d_out, expected.refracted),
                   tol_unit);
      ok &= report("abs(|d'| - 1)", std::abs(norm(d_out) - 1.0), tol_unit);
      ok &= report("|n |d x n_hat| - n' |d' x n_hat||",
                   std::abs(sc.n * norm(cross(sc.d, n_hat)) -
                            sc.n_prime * norm(cross(d_out, n_hat))),
                   tol_snell);
      ok &= report("|d'_x|", std::abs(d_out.x), tol_exact);
    }
    if (!ok) {
      ++failures;
    }
  }

  for (const char id : std::string_view{"ABCDEFG"}) {
    if (reported.find(id) == std::string::npos) {
      std::printf("FAIL: sub-case %c missing\n", id);
      ++failures;
    }
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
