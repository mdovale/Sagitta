// VAL-L1-001 in docs/VALIDATION.md is the spec of this test. Ray geometry and
// the axis-parallel traces use the closed forms there. The 30-degree trace
// uses the CPU reference on the closed-form ray, not on the library's ray.

#include "sagitta/fan.hpp"
#include "sagitta/intersect.hpp"
#include "sagitta/refract.hpp"
#include "sagitta_l1_build_info.hpp"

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

enum class Oracle { axis_parallel, reference_on_closed_form_ray };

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
  Status status;
  Oracle oracle;
  Vec3 direction_exp;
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

ExpectedTrace reference_trace(Vec3 origin, Vec3 direction, double curvature,
                              double n, double n_prime) {
  const sagitta::Intersection hit =
      sagitta::intersect_sphere(curvature, origin, direction);
  if (hit.status == sagitta::IntersectionStatus::miss) {
    return expected_miss;
  }
  const sagitta::Refraction out =
      sagitta::refract(direction, hit.normal, n, n_prime);
  if (out.status == sagitta::RefractionStatus::total_internal_reflection) {
    return {Status::tir, hit.t, hit.point, hit.normal, nan3};
  }
  return {Status::refracted, hit.t, hit.point, hit.normal, out.direction};
}

Status from_traced(const sagitta::TracedMeridionalRay &traced) {
  if (traced.intersection.status == sagitta::IntersectionStatus::miss) {
    return Status::miss;
  }
  if (traced.refraction.status ==
      sagitta::RefractionStatus::total_internal_reflection) {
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

// VAL-L1-001 tolerances, accepted 2026-12-12. Changing one requires the
// maintainer. Lengths are in mm. u = 2^-53.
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

std::array<Sample, 4> make_samples() {
  constexpr Vec3 axis{0.0, 0.0, 1.0};
  const Vec3 field30{0.0, 0.5, std::sqrt(3.0) / 2.0};
  return {{
      {'A', "chief", 0.0, 10.0, -10.0, 0.0, 1.0 / 50.0, 1.0, 1.5,
       Status::refracted, Oracle::axis_parallel, axis},
      {'B', "height", 0.0, 10.0, -10.0, 1.0, 1.0 / 50.0, 1.0, 1.5,
       Status::refracted, Oracle::axis_parallel, axis},
      {'C', "field", 30.0, 20.0, -10.0, 0.5, 1.0 / 50.0, 1.0, 1.5,
       Status::refracted, Oracle::reference_on_closed_form_ray, field30},
      {'D', "miss", 0.0, 60.0, -10.0, 1.0, 1.0 / 50.0, 1.0, 1.5, Status::miss,
       Oracle::axis_parallel, axis},
  }};
}

} // namespace

int main() {
  int failures = 0;
  std::string reported;

  std::printf("VAL-L1-001 l1_meridional_fan_analytic\n");
  std::printf("compiler: %s %s\n", sagitta_build_info::compiler_id,
              sagitta_build_info::compiler_version);
  std::printf("build type: %s\n", sagitta_build_info::build_type);
  std::printf("compile commands: as recorded in compile_commands.json, "
              "without dependency-file options\n");
  for (const auto &entry : sagitta_build_info::compile_commands) {
    std::printf("compile command (%s): %s\n", entry.source, entry.command);
  }

  const auto samples = make_samples();
  std::array<sagitta::TracedMeridionalRay, 4> traced{};
  for (std::size_t i = 0; i < samples.size(); ++i) {
    // Each sample is its own fan: field, radius and pupil plane differ.
    const double one[] = {samples[i].pupil_y};
    sagitta::TracedMeridionalRay out[1]{};
    if (!sagitta::trace_meridional_fan(
            samples[i].field_deg, one, samples[i].pupil_radius_mm,
            samples[i].pupil_z_mm, samples[i].curvature, samples[i].n,
            samples[i].n_prime, out)) {
      std::printf("sub-case %c (%s): FAIL: fan rejected its inputs\n",
                  samples[i].id, samples[i].name);
      ++failures;
      continue;
    }
    traced[i] = out[0];
  }

  // One fan of the two on-axis samples, which share a field and a pupil.
  {
    const double on_axis[] = {0.0, 1.0};
    sagitta::TracedMeridionalRay pair[2]{};
    if (!sagitta::trace_meridional_fan(0.0, on_axis, 10.0, -10.0, 1.0 / 50.0, 1.0,
                                     1.5, pair)) {
      std::printf("FAIL: on-axis fan rejected its inputs\n");
      ++failures;
    } else if (pair[0].ray.origin.y != traced[0].ray.origin.y ||
               pair[1].ray.origin.y != traced[1].ray.origin.y) {
      std::printf("FAIL: on-axis fan disagrees with the single-ray calls\n");
      ++failures;
    }
  }

  for (std::size_t i = 0; i < samples.size(); ++i) {
    const Sample &sample = samples[i];
    reported += sample.id;
    const sagitta::TracedMeridionalRay &got = traced[i];
    const Status got_status = from_traced(got);
    const double y0 = sample.pupil_y * sample.pupil_radius_mm;
    const Vec3 origin_exp{0.0, y0, sample.pupil_z_mm};

    std::printf("sub-case %c (%s): expected %s, returned %s\n", sample.id,
                sample.name, to_string(sample.status), to_string(got_status));
    if (got_status != sample.status) {
      std::printf("  FAIL: status mismatch\n");
      ++failures;
    }

    bool ok = true;
    ok &= report("|P0_x| (mm)", std::abs(got.ray.origin.x), tol_exact);
    ok &= report("|P0_y - Py rho| (mm)",
                 std::abs(got.ray.origin.y - origin_exp.y), tol_exact);
    ok &= report("|P0_z - z_p| (mm)", std::abs(got.ray.origin.z - origin_exp.z),
                 tol_exact);
    ok &=
        report("max|d - d_exp|",
               max_abs_diff(got.ray.direction, sample.direction_exp), tol_unit);
    ok &= report("abs(|d| - 1)", std::abs(norm(got.ray.direction) - 1.0),
                 tol_unit);

    const ExpectedTrace expected =
        sample.oracle == Oracle::axis_parallel
            ? axis_parallel(sample.curvature, y0, sample.pupil_z_mm,
                            sample.n / sample.n_prime)
            : reference_trace(origin_exp, sample.direction_exp,
                              sample.curvature, sample.n, sample.n_prime);
    if (expected.status != sample.status) {
      std::printf("  FAIL: oracle gives %s\n", to_string(expected.status));
      ++failures;
    }

    if (is_hit(sample.status) && is_hit(got_status)) {
      const Vec3 p = got.intersection.point;
      const Vec3 on_line{
          got.ray.origin.x + got.intersection.t * got.ray.direction.x,
          got.ray.origin.y + got.intersection.t * got.ray.direction.y,
          got.ray.origin.z + got.intersection.t * got.ray.direction.z};
      ok &= report("|t - t_exp| (mm)",
                   std::abs(got.intersection.t - expected.t), tol_length);
      ok &= report("max|P - P_exp| (mm)", max_abs_diff(p, expected.point),
                   tol_length);
      ok &= report("max|n_hat - n_hat_exp|",
                   max_abs_diff(got.intersection.normal, expected.normal),
                   tol_unit);
      ok &= report(
          "|F(P)| (mm)",
          std::abs(sample.curvature * (p.x * p.x + p.y * p.y + p.z * p.z) -
                   2.0 * p.z),
          tol_length);
      ok &= report("|P - (P0 + t d)| (mm)",
                   norm({p.x - on_line.x, p.y - on_line.y, p.z - on_line.z}),
                   tol_length);
      ok &= report("|P_x| (mm)", std::abs(p.x), tol_exact);
    }
    if (sample.status == Status::refracted && got_status == Status::refracted) {
      const Vec3 d_out = got.refraction.direction;
      const Vec3 n_hat = got.intersection.normal;
      ok &= report("max|d' - d'_exp|", max_abs_diff(d_out, expected.direction),
                   tol_unit);
      ok &= report("abs(|d'| - 1)", std::abs(norm(d_out) - 1.0), tol_unit);
      ok &= report("|n |d x n_hat| - n' |d' x n_hat||",
                   std::abs(sample.n * norm(cross(got.ray.direction, n_hat)) -
                            sample.n_prime * norm(cross(d_out, n_hat))),
                   tol_snell);
      ok &= report("|d'_x|", std::abs(d_out.x), tol_exact);
    }
    if (!ok) {
      ++failures;
    }
  }

  for (const char id : std::string_view{"ABCD"}) {
    if (reported.find(id) == std::string::npos) {
      std::printf("FAIL: sub-case %c missing\n", id);
      ++failures;
    }
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
