// Shared VAL-L1-005 loop. The CPU fan builds each ray in fp64 and traces both
// surfaces. Each surface is one launch of trace_sphere. Between them the host
// subtracts the thickness from the GPU point and copies the GPU direction.
// The direction is not renormalized. There is no batch.

#ifndef SAGITTA_L1_TWO_SURFACE_FAN_PARITY_HPP
#define SAGITTA_L1_TWO_SURFACE_FAN_PARITY_HPP

#include "sagitta/sphere_trace.hpp"
#include "sagitta/transfer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>

namespace l1_two_surface_fan_parity {

using sagitta::Vec3;

constexpr double kThicknessMm = 10.0;
constexpr double kCurvature2 = 0.0;
constexpr double kNAfter = 1.0;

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

inline Status from_intersection(sagitta::IntersectionStatus intersection,
                                sagitta::RefractionStatus refraction) {
  if (intersection == sagitta::IntersectionStatus::miss) {
    return Status::miss;
  }
  if (refraction == sagitta::RefractionStatus::total_internal_reflection) {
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

inline Promoted promoted(double curvature, Vec3 origin, Vec3 direction,
                         double n, double n_prime) {
  const auto f = [](double value) {
    return static_cast<double>(sagitta::round_to_fp32(value));
  };
  return {f(curvature),
          {f(origin.x), f(origin.y), f(origin.z)},
          {f(direction.x), f(direction.y), f(direction.z)},
          f(n),
          f(n_prime)};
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

// VAL-L1-002 tolerances, accepted 2026-12-12. Changing one requires the
// maintainer. Lengths are in mm.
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

inline bool report_surface(const char *prefix, const Promoted &in,
                           const sagitta::SphereTrace &got,
                           Status expected_status, Status got_status,
                           double t_ref, Vec3 point_ref, Vec3 normal_ref,
                           Vec3 direction_ref) {
  bool ok = true;
  if (is_hit(expected_status) && is_hit(got_status)) {
    const Vec3 p = got.point;
    const Vec3 on_line{in.origin.x + got.t * in.direction.x,
                       in.origin.y + got.t * in.direction.y,
                       in.origin.z + got.t * in.direction.z};
    char label[64];
    std::snprintf(label, sizeof(label), "%s |t - t_ref| (mm)", prefix);
    ok &= report(label, std::abs(got.t - t_ref), tol_position);
    std::snprintf(label, sizeof(label), "%s max|P - P_ref| (mm)", prefix);
    ok &= report(label, max_abs_diff(p, point_ref), tol_position);
    std::snprintf(label, sizeof(label), "%s max|n_hat - n_hat_ref|", prefix);
    ok &= report(label, max_abs_diff(got.normal, normal_ref), tol_direction);
    std::snprintf(label, sizeof(label), "%s |F(P)| (mm)", prefix);
    ok &= report(label,
                 std::abs(in.curvature * (p.x * p.x + p.y * p.y + p.z * p.z) -
                          2.0 * p.z),
                 tol_position);
    std::snprintf(label, sizeof(label), "%s |P - (P0 + t d)| (mm)", prefix);
    ok &=
        report(label, norm({p.x - on_line.x, p.y - on_line.y, p.z - on_line.z}),
               tol_line);
    std::snprintf(label, sizeof(label), "%s |P_x| (mm)", prefix);
    ok &= report(label, std::abs(p.x), tol_exact);
  }
  if (expected_status == Status::refracted && got_status == Status::refracted) {
    const Vec3 d_out = got.direction;
    char label[64];
    std::snprintf(label, sizeof(label), "%s max|d' - d'_ref|", prefix);
    ok &= report(label, max_abs_diff(d_out, direction_ref), tol_direction);
    std::snprintf(label, sizeof(label), "%s abs(|d'| - 1)", prefix);
    ok &= report(label, std::abs(norm(d_out) - 1.0), tol_direction);
    std::snprintf(label, sizeof(label), "%s Snell residual", prefix);
    ok &= report(label,
                 std::abs(in.n * norm(cross(in.direction, got.normal)) -
                          in.n_prime * norm(cross(d_out, got.normal))),
                 tol_snell);
    std::snprintf(label, sizeof(label), "%s |d'_x|", prefix);
    ok &= report(label, std::abs(d_out.x), tol_exact);
  }
  return ok;
}

// launch(curvature, origin, direction, n, n_prime, trace, error, capacity)
// returns false on a launch failure. The trace is then ignored.
template <typename Launch> int run(Launch launch) {
  int failures = 0;
  std::string reported;
  char error[512];

  for (const Sample &sample : make_samples()) {
    reported += sample.id;
    const sagitta::TwoSurfaceTrace expected =
        sagitta::trace_meridional_two_surfaces(
            sample.field_deg, sample.pupil_y, sample.pupil_radius_mm,
            sample.pupil_z_mm, sample.curvature, sample.n, sample.n_prime,
            kThicknessMm, kCurvature2, kNAfter);
    const Status expected_first = from_intersection(
        expected.first.intersection.status, expected.first.refraction.status);

    sagitta::SphereTrace first{};
    if (!launch(sample.curvature, expected.first.ray.origin,
                expected.first.ray.direction, sample.n, sample.n_prime, first,
                error, sizeof error)) {
      std::printf("sample %c (%s): FAIL: %s\n", sample.id, sample.name, error);
      ++failures;
      continue;
    }
    const Status got_first = from_trace(first.status);
    std::printf("sample %c (%s): surface 1 reference %s, returned %s\n",
                sample.id, sample.name, to_string(expected_first),
                to_string(got_first));
    if (got_first != expected_first) {
      std::printf("  FAIL: surface 1 status mismatch\n");
      ++failures;
    }

    const Promoted in1 =
        promoted(sample.curvature, expected.first.ray.origin,
                 expected.first.ray.direction, sample.n, sample.n_prime);
    bool ok = report_surface("s1", in1, first, expected_first, got_first,
                             expected.first.intersection.t,
                             expected.first.intersection.point,
                             expected.first.intersection.normal,
                             expected.first.refraction.direction);

    if (expected_first == Status::refracted && got_first == Status::refracted) {
      const Vec3 origin2{first.point.x, first.point.y,
                         first.point.z - kThicknessMm};
      const Vec3 direction2 = first.direction;
      sagitta::SphereTrace second{};
      if (!launch(kCurvature2, origin2, direction2, sample.n_prime, kNAfter,
                  second, error, sizeof error)) {
        std::printf("  FAIL: surface 2: %s\n", error);
        ++failures;
      } else {
        const Status expected_second =
            from_intersection(expected.second_intersection.status,
                              expected.second_refraction.status);
        const Status got_second = from_trace(second.status);
        std::printf("  surface 2 reference %s, returned %s\n",
                    to_string(expected_second), to_string(got_second));
        if (got_second != expected_second) {
          std::printf("  FAIL: surface 2 status mismatch\n");
          ++failures;
        }
        const Promoted in2 =
            promoted(kCurvature2, origin2, direction2, sample.n_prime, kNAfter);
        ok &= report_surface("s2", in2, second, expected_second, got_second,
                             expected.second_intersection.t,
                             expected.second_intersection.point,
                             expected.second_intersection.normal,
                             expected.second_refraction.direction);
      }
    } else if (expected_first != Status::refracted) {
      std::printf("  surface 2 not launched\n");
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

} // namespace l1_two_surface_fan_parity

#endif
