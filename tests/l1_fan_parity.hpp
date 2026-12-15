// Shared VAL-L1-002 loop. The CPU fan builds each ray in fp64 and traces it.
// The GPU launch is trace_sphere on that ray, one sample at a time. The launch
// rounds each scalar to fp32 and does not renormalize the direction.

#ifndef SAGITTA_L1_FAN_PARITY_HPP
#define SAGITTA_L1_FAN_PARITY_HPP

#include "sagitta/fan.hpp"
#include "sagitta/sphere_trace.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>

namespace l1_fan_parity {

using sagitta::Vec3;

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

struct Sample {
  char id;
  const char *name;
  double field_deg;
  double pupil_radius_mm;
  double pupil_z_mm;
  double pupil_y;
  double curvature;
  double n;
  double n_prime;
};

inline std::array<Sample, 4> make_samples() {
  return {{
      {'A', "chief", 0.0, 10.0, -10.0, 0.0, 1.0 / 50.0, 1.0, 1.5},
      {'B', "height", 0.0, 10.0, -10.0, 1.0, 1.0 / 50.0, 1.0, 1.5},
      {'C', "field", 30.0, 20.0, -10.0, 0.5, 1.0 / 50.0, 1.0, 1.5},
      {'D', "miss", 0.0, 60.0, -10.0, 1.0, 1.0 / 50.0, 1.0, 1.5},
  }};
}

inline Status from_fan(const sagitta::TracedMeridionalRay &traced) {
  if (traced.intersection.status == sagitta::IntersectionStatus::miss) {
    return Status::miss;
  }
  if (traced.refraction.status ==
      sagitta::RefractionStatus::total_internal_reflection) {
    return Status::tir;
  }
  return Status::refracted;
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

struct Promoted {
  double curvature;
  Vec3 origin;
  Vec3 direction;
  double n;
  double n_prime;
};

inline Promoted promoted_ray(const Sample &sample,
                             const sagitta::MeridionalRay &ray) {
  const auto f = [](double value) {
    return static_cast<double>(sagitta::round_to_fp32(value));
  };
  return {f(sample.curvature),
          {f(ray.origin.x), f(ray.origin.y), f(ray.origin.z)},
          {f(ray.direction.x), f(ray.direction.y), f(ray.direction.z)},
          f(sample.n),
          f(sample.n_prime)};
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

// VAL-L1-002 tolerances, accepted 2026-12-12. VAL-L1-005 uses the same
// bounds. Changing one requires the maintainer. Lengths are in mm.
constexpr double tol_position = 4e-6;
constexpr double tol_line = 1e-6;
constexpr double tol_direction = 4e-7;
constexpr double tol_snell = 8e-8;
constexpr double tol_exact = 0.0;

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

// launch(sample, ray, trace, error, error_capacity) returns false on a launch
// failure. The trace is then ignored.
template <typename Launch> int run(Launch launch) {
  int failures = 0;
  std::string reported;
  char error[512];

  for (const Sample &sample : make_samples()) {
    reported += sample.id;
    const sagitta::TracedMeridionalRay expected = sagitta::trace_meridional_ray(
        sample.field_deg, sample.pupil_y, sample.pupil_radius_mm,
        sample.pupil_z_mm, sample.curvature, sample.n, sample.n_prime);
    sagitta::SphereTrace got{};
    if (!launch(sample, expected.ray, got, error, sizeof error)) {
      std::printf("sample %c (%s): FAIL: %s\n", sample.id, sample.name, error);
      ++failures;
      continue;
    }
    const Status expected_status = from_fan(expected);
    const Status got_status = from_trace(got.status);

    std::printf("sample %c (%s): reference %s, returned %s\n", sample.id,
                sample.name, to_string(expected_status), to_string(got_status));
    if (got_status != expected_status) {
      std::printf("  FAIL: status mismatch\n");
      ++failures;
    }

    const Promoted in = promoted_ray(sample, expected.ray);
    bool ok = true;
    if (is_hit(expected_status) && is_hit(got_status)) {
      const Vec3 p = got.point;
      const Vec3 on_line{in.origin.x + got.t * in.direction.x,
                         in.origin.y + got.t * in.direction.y,
                         in.origin.z + got.t * in.direction.z};
      ok &= report("|t - t_ref| (mm)",
                   std::abs(got.t - expected.intersection.t), tol_position);
      ok &= report("max|P - P_ref| (mm)",
                   max_abs_diff(p, expected.intersection.point), tol_position);
      ok &= report("max|n_hat - n_hat_ref|",
                   max_abs_diff(got.normal, expected.intersection.normal),
                   tol_direction);
      ok &= report("|F(P)| (mm)",
                   std::abs(in.curvature * (p.x * p.x + p.y * p.y + p.z * p.z) -
                            2.0 * p.z),
                   tol_position);
      ok &= report("|P - (P0 + t d)| (mm)",
                   norm({p.x - on_line.x, p.y - on_line.y, p.z - on_line.z}),
                   tol_line);
      ok &= report("|P_x| (mm)", std::abs(p.x), tol_exact);
    }
    if (expected_status == Status::refracted &&
        got_status == Status::refracted) {
      const Vec3 d_out = got.direction;
      ok &= report("max|d' - d'_ref|",
                   max_abs_diff(d_out, expected.refraction.direction),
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

  for (const char id : std::string_view{"ABCD"}) {
    if (reported.find(id) == std::string::npos) {
      std::printf("FAIL: sample %c missing\n", id);
      ++failures;
    }
  }
  return failures;
}

} // namespace l1_fan_parity

#endif
