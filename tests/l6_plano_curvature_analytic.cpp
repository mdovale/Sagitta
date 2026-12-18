// VAL-L6-001 in docs/VALIDATION.md is the spec of this test.
// The target direction and the curvature formula are the closed form in
// this file. The test does not call trace_meridional_two_surfaces,
// intersect_sphere, refract, or optimize_plano_curvature to obtain them.
// The book's paraxial answer row is not an expected value.

#include "sagitta/optimize.hpp"
#include "sagitta/transfer.hpp"
#include "sagitta_l6_plano_curvature_analytic_build_info.hpp"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>

namespace {

constexpr double nan = std::numeric_limits<double>::quiet_NaN();
constexpr const char *tolerance = "(tolerance to be set by measurement)";

struct ClosedDirection {
  double m2 = nan;
  bool not_real = false;
  bool k1_negative = false;
  bool k2_negative = false;
  bool t1_nonpositive = false;
  bool t2_nonpositive = false;
  bool n1_zero = false;
};

// Direction half of the VAL-L5-001 closed form. mu1 = n/n', mu2 = n'/n''.
ClosedDirection closed_direction(double curvature, double y0, double z0,
                                 double n, double n_prime, double thickness_mm,
                                 double n_after) {
  ClosedDirection out;
  const double mu1 = n / n_prime;
  const double mu2 = n_prime / n_after;
  const double rad_s = 1.0 - curvature * curvature * y0 * y0;
  if (!(rad_s >= 0.0)) {
    out.not_real = true;
    return out;
  }
  const double s = std::sqrt(rad_s);
  const double k1 = 1.0 - mu1 * mu1 * curvature * curvature * y0 * y0;
  out.k1_negative = k1 < 0.0;
  if (k1 < 0.0) {
    return out;
  }
  const double g = std::sqrt(k1) - mu1 * s;
  const double m1 = -curvature * y0 * g;
  const double n1 = mu1 + s * g;
  const double z_s = curvature * y0 * y0 / (1.0 + s);
  const double t1 = z_s - z0;
  out.t1_nonpositive = t1 <= 0.0;
  out.n1_zero = n1 == 0.0;
  if (n1 == 0.0) {
    return out;
  }
  const double t2 = (thickness_mm - z_s) / n1;
  out.t2_nonpositive = t2 <= 0.0;
  const double k2 = 1.0 - mu2 * mu2 * m1 * m1;
  out.k2_negative = k2 < 0.0;
  if (k2 < 0.0) {
    return out;
  }
  out.m2 = mu2 * m1;
  return out;
}

bool closed_is_refraction(const ClosedDirection &form) {
  return !form.not_real && !form.k1_negative && !form.k2_negative &&
         !form.t1_nonpositive && !form.t2_nonpositive && !form.n1_zero &&
         std::isfinite(form.m2);
}

struct SampleTrace {
  bool refracted = false;
  bool x_zero = false;
  double direction_y = nan;
  double merit = nan;
  const char *status = "miss";
};

SampleTrace trace_sample(double curvature, double target, double field_deg,
                         double pupil_y, double pupil_radius_mm,
                         double pupil_z_mm, double n, double n_prime,
                         double thickness_mm, double n_after) {
  const sagitta::TwoSurfaceTrace got = sagitta::trace_meridional_two_surfaces(
      field_deg, pupil_y, pupil_radius_mm, pupil_z_mm, curvature, n, n_prime,
      thickness_mm, 0.0, n_after);
  SampleTrace out;
  const bool first_hit =
      got.first.intersection.status == sagitta::IntersectionStatus::hit;
  const bool first_refracted =
      got.first.refraction.status == sagitta::RefractionStatus::refracted;
  const bool second_hit =
      got.second_intersection.status == sagitta::IntersectionStatus::hit;
  const bool second_refracted =
      got.second_refraction.status == sagitta::RefractionStatus::refracted;
  out.refracted =
      first_hit && first_refracted && second_hit && second_refracted;
  if (!first_hit) {
    out.status = "miss";
  } else if (!first_refracted) {
    out.status = "total_internal_reflection";
  } else if (!second_hit) {
    out.status = "miss";
  } else if (!second_refracted) {
    out.status = "total_internal_reflection";
  } else {
    out.status = "refracted";
  }
  out.direction_y = got.second_refraction.direction.y;
  const double delta = out.direction_y - target;
  out.merit = delta * delta;
  out.x_zero = got.first.intersection.point.x == 0.0 &&
               got.second_intersection.point.x == 0.0 &&
               got.first.refraction.direction.x == 0.0 &&
               got.second_refraction.direction.x == 0.0;
  return out;
}

int count_text(const std::string &haystack, const char *needle) {
  int found = 0;
  const std::size_t length = std::char_traits<char>::length(needle);
  std::size_t pos = 0;
  while ((pos = haystack.find(needle, pos)) != std::string::npos) {
    ++found;
    pos += length;
  }
  return found;
}

void require_finite(int &failures, double value) {
  if (!std::isfinite(value)) {
    std::printf("FAIL: a printed value is not finite\n");
    ++failures;
  }
}

} // namespace

int main() {
  int failures = 0;
  std::string output;
  char line[8192];

  const auto emit = [&](const char *text) {
    std::fputs(text, stdout);
    output += text;
  };
  const auto emit_line = [&](const char *fmt, auto... args) {
    const int wrote = std::snprintf(line, sizeof(line), fmt, args...);
    if (wrote < 0 || static_cast<std::size_t>(wrote) >= sizeof(line)) {
      std::printf("FAIL: a required line was truncated\n");
      ++failures;
      return;
    }
    emit(line);
  };

  std::printf("VAL-L6-001 l6_plano_curvature_analytic\n");
  output += "VAL-L6-001 l6_plano_curvature_analytic\n";
  std::printf("compiler: %s %s\n", sagitta_build_info::compiler_id,
              sagitta_build_info::compiler_version);
  std::snprintf(line, sizeof(line), "compiler: %s %s\n",
                sagitta_build_info::compiler_id,
                sagitta_build_info::compiler_version);
  output += line;
  std::printf("build type: %s\n", sagitta_build_info::build_type);
  std::snprintf(line, sizeof(line), "build type: %s\n",
                sagitta_build_info::build_type);
  output += line;
  std::printf("compile commands: as recorded in compile_commands.json, "
              "without dependency-file options\n");
  output += "compile commands: as recorded in compile_commands.json, "
            "without dependency-file options\n";
  int compile_lines = 0;
  for (const auto &entry : sagitta_build_info::compile_commands) {
    const int wrote =
        std::snprintf(line, sizeof(line), "compile command (%s): %s\n",
                      entry.source, entry.command);
    if (wrote < 0 || static_cast<std::size_t>(wrote) >= sizeof(line)) {
      std::printf("FAIL: a compile command line was truncated\n");
      ++failures;
      continue;
    }
    emit(line);
    ++compile_lines;
  }

  constexpr double curvature_lo = 0.01;
  constexpr double curvature_hi = 0.03;
  constexpr int iterations = 8;
  constexpr double radius_cm = 5.0;
  constexpr double thickness_cm = 5.0;
  constexpr double n = 1.0;
  constexpr double n_prime = 1.5;
  constexpr double n_after = 1.0;
  constexpr double thickness_mm = 50.0;
  constexpr double curvature_2 = 0.0;
  constexpr double field_deg = 0.0;
  constexpr double pupil_radius_mm = 10.0;
  constexpr double pupil_z_mm = -10.0;
  constexpr double pupil_y = 1.0;
  constexpr double curvature_formula = 1.0 / 50.0;
  const double y0 = pupil_y * pupil_radius_mm;

  const ClosedDirection at_lo = closed_direction(
      curvature_lo, y0, pupil_z_mm, n, n_prime, thickness_mm, n_after);
  const ClosedDirection at_hi = closed_direction(
      curvature_hi, y0, pupil_z_mm, n, n_prime, thickness_mm, n_after);
  const ClosedDirection at_star = closed_direction(
      curvature_formula, y0, pupil_z_mm, n, n_prime, thickness_mm, n_after);
  const double target = at_star.m2;
  const double merit_formula = (target - target) * (target - target);

  double samples[10];
  for (double &sample : samples) {
    sample = std::numeric_limits<double>::quiet_NaN();
  }
  sagitta::PlanoCurvatureSearch search{};
  const bool ran = sagitta::optimize_plano_curvature(
      curvature_lo, curvature_hi, iterations, target, field_deg, pupil_y,
      pupil_radius_mm, pupil_z_mm, n, n_prime, thickness_mm, n_after, samples,
      search);

  const SampleTrace returned = trace_sample(
      search.curvature, target, field_deg, pupil_y, pupil_radius_mm, pupil_z_mm,
      n, n_prime, thickness_mm, n_after);
  const SampleTrace end_lo =
      trace_sample(curvature_lo, target, field_deg, pupil_y, pupil_radius_mm,
                   pupil_z_mm, n, n_prime, thickness_mm, n_after);
  const SampleTrace end_hi =
      trace_sample(curvature_hi, target, field_deg, pupil_y, pupil_radius_mm,
                   pupil_z_mm, n, n_prime, thickness_mm, n_after);

  const double curvature_diff = std::abs(search.curvature - curvature_formula);
  const double merit_diff = std::abs(search.merit - merit_formula);

  emit_line("inputs curvature_lo %.17g curvature_hi %.17g iterations %.17g "
            "curvature_formula %.17g target_direction_y %.17g radius_cm %.17g "
            "thickness_cm %.17g n %.17g n_prime %.17g n_after %.17g "
            "thickness_mm %.17g curvature_2 %.17g field_deg %.17g "
            "pupil_radius_mm %.17g pupil_z_mm %.17g Py %.17g\n",
            curvature_lo, curvature_hi, static_cast<double>(iterations),
            curvature_formula, target, radius_cm, thickness_cm, n, n_prime,
            n_after, thickness_mm, curvature_2, field_deg, pupil_radius_mm,
            pupil_z_mm, pupil_y);
  emit_line("search evaluations %.17g bracket_lo %.17g bracket_hi %.17g "
            "curvature %.17g curvature_formula %.17g "
            "|curvature - curvature_formula| %.17g %s merit %.17g "
            "merit_formula %.17g |merit - merit_formula| %.17g %s\n",
            static_cast<double>(search.evaluations), search.bracket_lo,
            search.bracket_hi, search.curvature, curvature_formula,
            curvature_diff, tolerance, search.merit, merit_formula, merit_diff,
            tolerance);
  emit_line("endpoints merit_lo %.17g merit_hi %.17g\n", end_lo.merit,
            end_hi.merit);
  emit_line("returned status %s direction_y %.17g\n", returned.status,
            returned.direction_y);

  if (output.find("VAL-L6-001 l6_plano_curvature_analytic\n") ==
      std::string::npos) {
    std::printf("FAIL: missing header\n");
    ++failures;
  }
  if (output.find("compiler: ") == std::string::npos) {
    std::printf("FAIL: missing compiler line\n");
    ++failures;
  }
  if (output.find("build type: ") == std::string::npos) {
    std::printf("FAIL: missing build type\n");
    ++failures;
  }
  if (compile_lines == 0 ||
      output.find("compile command (") == std::string::npos) {
    std::printf("FAIL: missing compile command\n");
    ++failures;
  }
  if (count_text(output, "inputs curvature_lo ") != 1) {
    std::printf("FAIL: missing inputs line\n");
    ++failures;
  }
  if (count_text(output, "search evaluations ") != 1) {
    std::printf("FAIL: missing search line\n");
    ++failures;
  }
  if (count_text(output, "endpoints merit_lo ") != 1) {
    std::printf("FAIL: missing endpoints line\n");
    ++failures;
  }
  if (count_text(output, "returned status ") != 1) {
    std::printf("FAIL: missing returned line\n");
    ++failures;
  }
  if (count_text(output, tolerance) != 2) {
    std::printf("FAIL: a regression bound line is missing\n");
    ++failures;
  }

  if (!closed_is_refraction(at_lo)) {
    std::printf("FAIL: closed form at 0.01 is not a refraction\n");
    ++failures;
  }
  if (!closed_is_refraction(at_hi)) {
    std::printf("FAIL: closed form at 0.03 is not a refraction\n");
    ++failures;
  }
  if (!closed_is_refraction(at_star)) {
    std::printf("FAIL: closed form at c* is not a refraction\n");
    ++failures;
  }

  if (!ran) {
    std::printf("FAIL: optimize_plano_curvature returned false\n");
    ++failures;
  }
  if (search.evaluations != 10) {
    std::printf("FAIL: evaluations is %d\n", search.evaluations);
    ++failures;
  }

  const double rho = (std::sqrt(5.0) - 1.0) / 2.0;
  const double h0 = curvature_hi - curvature_lo;
  const double first = curvature_lo + (1.0 - rho) * h0;
  const double second = curvature_lo + rho * h0;
  if (samples[0] != first) {
    std::printf("FAIL: first sample %.17g is not %.17g\n", samples[0], first);
    ++failures;
  }
  if (samples[1] != second) {
    std::printf("FAIL: second sample %.17g is not %.17g\n", samples[1], second);
    ++failures;
  }

  bool returned_is_sample = false;
  for (double sample : samples) {
    if (!(sample >= curvature_lo && sample <= curvature_hi)) {
      std::printf("FAIL: a sample lies outside the search bracket\n");
      ++failures;
    }
    const SampleTrace traced =
        trace_sample(sample, target, field_deg, pupil_y, pupil_radius_mm,
                     pupil_z_mm, n, n_prime, thickness_mm, n_after);
    if (!traced.refracted) {
      std::printf("FAIL: a sample status is %s\n", traced.status);
      ++failures;
    }
    if (!traced.x_zero) {
      std::printf("FAIL: an x component is not 0\n");
      ++failures;
    }
    if (sample == search.curvature) {
      returned_is_sample = true;
    }
    if (sample >= search.bracket_lo && sample <= search.bracket_hi) {
      if (returned.merit > traced.merit) {
        std::printf("FAIL: returned merit is above a sample in the bracket\n");
        ++failures;
      }
      if (traced.merit == returned.merit && sample < search.curvature) {
        std::printf("FAIL: an equal merit has a smaller curvature\n");
        ++failures;
      }
    }
  }

  if (!(curvature_lo <= search.bracket_lo &&
        search.bracket_lo < search.bracket_hi &&
        search.bracket_hi <= curvature_hi)) {
    std::printf("FAIL: the reported bracket is not nested\n");
    ++failures;
  }
  if (!(search.bracket_hi - search.bracket_lo < curvature_hi - curvature_lo)) {
    std::printf("FAIL: the reported bracket did not shrink\n");
    ++failures;
  }
  if (!returned_is_sample || !(search.curvature >= search.bracket_lo &&
                               search.curvature <= search.bracket_hi)) {
    std::printf(
        "FAIL: the returned curvature is not a sample in the bracket\n");
    ++failures;
  }
  if (search.merit != returned.merit) {
    std::printf("FAIL: the reported merit differs from the recomputation\n");
    ++failures;
  }
  if (!end_lo.refracted || !end_hi.refracted) {
    std::printf("FAIL: an endpoint is not a refraction\n");
    ++failures;
  }
  if (returned.merit > end_lo.merit || returned.merit > end_hi.merit) {
    std::printf("FAIL: the returned merit is above an endpoint merit\n");
    ++failures;
  }

  const double printed[] = {curvature_lo,
                            curvature_hi,
                            static_cast<double>(iterations),
                            curvature_formula,
                            target,
                            radius_cm,
                            thickness_cm,
                            n,
                            n_prime,
                            n_after,
                            thickness_mm,
                            curvature_2,
                            field_deg,
                            pupil_radius_mm,
                            pupil_z_mm,
                            pupil_y,
                            static_cast<double>(search.evaluations),
                            search.bracket_lo,
                            search.bracket_hi,
                            search.curvature,
                            curvature_diff,
                            search.merit,
                            merit_formula,
                            merit_diff,
                            end_lo.merit,
                            end_hi.merit,
                            returned.direction_y};
  for (double value : printed) {
    require_finite(failures, value);
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
