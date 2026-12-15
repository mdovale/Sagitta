// Shared VAL-M1-001 loop. docs/VALIDATION.md is the spec. The reference is
// the CPU fp64 library on the original inputs. Residuals use the fp32 inputs
// promoted back to fp64 and the GPU outputs.

#ifndef SAGITTA_M1_PARITY_HPP
#define SAGITTA_M1_PARITY_HPP

#include "sagitta/intersect.hpp"
#include "sagitta/refract.hpp"
#include "sagitta/sphere_trace.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <string_view>

namespace m1_parity {

using sagitta::Vec3;

constexpr double nan = std::numeric_limits<double>::quiet_NaN();
constexpr Vec3 nan3{nan, nan, nan};
constexpr double z0 = -10.0;
constexpr double r_c = 50.0;
constexpr Vec3 centre_c{0.0, 0.0, 50.0};

enum class Status { refracted, tir, miss };

inline const char *to_string(Status status) {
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

inline bool is_hit(Status status) { return status != Status::miss; }

struct SubCase {
  char id;
  const char *name;
  double c;
  double y0;
  Vec3 d;
  double n;
  double n_prime;
};

inline double centre_distance(double y0) {
  const double v_y = centre_c.y - y0;
  const double v_z = centre_c.z - z0;
  return std::sqrt(v_y * v_y + v_z * v_z);
}

inline Vec3 centre_aimed_direction(double y0) {
  const double norm = centre_distance(y0);
  return {(centre_c.x - 0.0) / norm, (centre_c.y - y0) / norm,
          (centre_c.z - z0) / norm};
}

inline std::array<SubCase, 7> make_sub_cases() {
  constexpr Vec3 axis{0.0, 0.0, 1.0};
  return {{
      {'A', "convex", 1.0 / 50.0, 10.0, axis, 1.0, 1.5},
      {'B', "concave", -1.0 / 50.0, 10.0, axis, 1.0, 1.5},
      {'C', "centre-aimed", 1.0 / 50.0, 10.0, centre_aimed_direction(10.0), 1.0,
       1.5},
      {'D', "plane", 0.0, 10.0, {0.0, 0.6, 0.8}, 1.0, 1.5},
      {'E', "TIR", 1.0 / 50.0, 40.0, axis, 1.5, 1.0},
      {'F', "miss", 1.0 / 50.0, 60.0, axis, 1.0, 1.5},
      {'G', "small curvature", 1e-8, 10.0, axis, 1.0, 1.5},
  }};
}

struct Reference {
  Status status;
  double t;
  Vec3 point;
  Vec3 normal;
  Vec3 direction;
};

inline Reference cpu_reference(const SubCase &sc) {
  const sagitta::Intersection hit =
      sagitta::intersect_sphere(sc.c, {0.0, sc.y0, z0}, sc.d);
  if (hit.status == sagitta::IntersectionStatus::miss) {
    return {Status::miss, nan, nan3, nan3, nan3};
  }
  const sagitta::Refraction out =
      sagitta::refract(sc.d, hit.normal, sc.n, sc.n_prime);
  if (out.status == sagitta::RefractionStatus::total_internal_reflection) {
    return {Status::tir, hit.t, hit.point, hit.normal, nan3};
  }
  return {Status::refracted, hit.t, hit.point, hit.normal, out.direction};
}

struct Promoted {
  double c;
  double y0;
  double z0;
  double n;
  double n_prime;
  Vec3 direction;
};

inline Promoted promoted_inputs(const SubCase &sc) {
  const auto f = [](double value) {
    return static_cast<double>(sagitta::round_to_fp32(value));
  };
  return {f(sc.c), f(sc.y0),      f(z0),
          f(sc.n), f(sc.n_prime), {f(sc.d.x), f(sc.d.y), f(sc.d.z)}};
}

inline double max_abs_diff(Vec3 a, Vec3 b) {
  return std::max(
      {std::abs(a.x - b.x), std::abs(a.y - b.y), std::abs(a.z - b.z)});
}

inline double norm(Vec3 a) {
  return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
}

inline Vec3 cross(Vec3 a, Vec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline Status from_trace(sagitta::TraceStatus status) {
  switch (status) {
  case sagitta::TraceStatus::refracted:
    return Status::refracted;
  case sagitta::TraceStatus::total_internal_reflection:
    return Status::tir;
  case sagitta::TraceStatus::miss:
    return Status::miss;
  }
  return Status::miss;
}

// VAL-M1-001 tolerances, accepted 2026-12-12. Changing one requires the
// maintainer. Lengths are in mm.
constexpr double tol_position = 8e-6;
constexpr double tol_line = 8e-7;
constexpr double tol_direction = 2e-7;
constexpr double tol_snell = 8e-8;
constexpr double tol_exact = 0.0;

// Prints one error and checks that it is finite and within tolerance.
inline bool report(const char *label, double value, double tolerance) {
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

// launch(sub-case, trace, error, error_capacity) returns false on a launch
// failure. The trace is then ignored.
template <typename Launch> int run(Launch launch) {
  int failures = 0;
  std::string reported;
  char error[512];

  for (const SubCase &sc : make_sub_cases()) {
    reported += sc.id;
    const Reference expected = cpu_reference(sc);
    sagitta::SphereTrace got{};
    if (!launch(sc, got, error, sizeof error)) {
      std::printf("sub-case %c (%s): FAIL: %s\n", sc.id, sc.name, error);
      ++failures;
      continue;
    }
    const Status got_status = from_trace(got.status);

    std::printf("sub-case %c (%s): reference %s, returned %s\n", sc.id, sc.name,
                to_string(expected.status), to_string(got_status));
    if (got_status != expected.status) {
      std::printf("  FAIL: status mismatch\n");
      ++failures;
    }

    const Promoted in = promoted_inputs(sc);
    bool ok = true;
    if (is_hit(expected.status) && is_hit(got_status)) {
      const Vec3 p = got.point;
      const Vec3 on_line{0.0 + got.t * in.direction.x,
                         in.y0 + got.t * in.direction.y,
                         in.z0 + got.t * in.direction.z};
      ok &= report("|t - t_ref| (mm)", std::abs(got.t - expected.t),
                   tol_position);
      ok &= report("max|P - P_ref| (mm)", max_abs_diff(p, expected.point),
                   tol_position);
      ok &= report("max|n_hat - n_hat_ref|",
                   max_abs_diff(got.normal, expected.normal), tol_direction);
      ok &= report(
          "|F(P)| (mm)",
          std::abs(in.c * (p.x * p.x + p.y * p.y + p.z * p.z) - 2.0 * p.z),
          tol_position);
      ok &= report("|P - (P0 + t d)| (mm)",
                   norm({p.x - on_line.x, p.y - on_line.y, p.z - on_line.z}),
                   tol_line);
      ok &= report("|P_x| (mm)", std::abs(p.x), tol_exact);
    }
    if (expected.status == Status::refracted &&
        got_status == Status::refracted) {
      const Vec3 d_out = got.direction;
      ok &= report("max|d' - d'_ref|", max_abs_diff(d_out, expected.direction),
                   tol_direction);
      ok &= report("abs(|d'| - 1)", std::abs(norm(d_out) - 1.0), tol_direction);
      ok &= report("|n |d x n_hat| - n' |d' x n_hat||",
                   std::abs(in.n * norm(cross(in.direction, got.normal)) -
                            in.n_prime * norm(cross(d_out, got.normal))),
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
  return failures;
}

} // namespace m1_parity

#endif
