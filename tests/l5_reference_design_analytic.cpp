// VAL-L5-001 in docs/VALIDATION.md is the spec of this test.
// The expected trace is the closed form in this file. It does not call
// trace_meridional_two_surfaces, intersect_sphere, or refract to obtain
// that trace. The book's paraxial answer row is not an expected value.

#include "sagitta/transfer.hpp"
#include "sagitta_l5_reference_design_analytic_build_info.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>

namespace {

constexpr double nan = std::numeric_limits<double>::quiet_NaN();
constexpr const char *tolerance = "(tolerance to be set by measurement)";

struct Formula {
  double t1 = nan;
  double t2 = nan;
  double p1y = nan;
  double p1z = nan;
  double m1 = nan;
  double n1 = nan;
  double p02y = nan;
  double p02z = nan;
  double p2y = nan;
  double p2z = nan;
  double m2 = nan;
  double n2 = nan;
  double z_cross = nan;
  bool k1_negative = false;
  bool k2_negative = false;
  bool t1_nonpositive = false;
  bool t2_nonpositive = false;
  bool n1_zero = false;
  bool m2_zero = false;
};

// VAL-M0-001 axis-parallel form, the VAL-L1-003 transfer, and the
// VAL-M0-001 plane form, at the published curvature, thickness, and
// indices. x components are 0.
Formula closed_form(double curvature, double y0, double z0, double n,
                    double n_prime, double thickness_mm, double n_after) {
  Formula out;
  const double mu1 = n / n_prime;
  const double a = 1.0 - curvature * curvature * y0 * y0;
  if (!(a >= 0.0)) {
    return out;
  }
  const double s = std::sqrt(a);
  const double z_s = curvature * y0 * y0 / (1.0 + s);
  out.t1 = z_s - z0;
  out.t1_nonpositive = out.t1 <= 0.0;
  out.p1y = y0;
  out.p1z = z_s;
  out.p02y = y0;
  out.p02z = z_s - thickness_mm;

  const double k1 = 1.0 - mu1 * mu1 * curvature * curvature * y0 * y0;
  out.k1_negative = k1 < 0.0;
  if (k1 < 0.0) {
    return out;
  }
  const double g = std::sqrt(k1) - mu1 * s;
  out.m1 = -curvature * y0 * g;
  out.n1 = mu1 + s * g;
  out.n1_zero = out.n1 == 0.0;
  if (out.n1 == 0.0) {
    return out;
  }

  const double mu2 = n_prime / n_after;
  out.t2 = (thickness_mm - z_s) / out.n1;
  out.t2_nonpositive = out.t2 <= 0.0;
  out.p2y = y0 + out.t2 * out.m1;
  out.p2z = 0.0;

  const double k2 = 1.0 - mu2 * mu2 * out.m1 * out.m1;
  out.k2_negative = k2 < 0.0;
  if (k2 < 0.0) {
    return out;
  }
  out.m2 = mu2 * out.m1;
  out.n2 = std::sqrt(k2);
  out.m2_zero = out.m2 == 0.0;
  if (out.m2 == 0.0) {
    return out;
  }
  out.z_cross = -out.p2y * out.n2 / out.m2;
  return out;
}

const char *surface_status(sagitta::IntersectionStatus hit,
                           sagitta::RefractionStatus refraction) {
  if (hit != sagitta::IntersectionStatus::hit) {
    return "miss";
  }
  if (refraction != sagitta::RefractionStatus::refracted) {
    return "total_internal_reflection";
  }
  return "refracted";
}

double abs_max(double a, double b, double c) {
  return std::max(a, std::max(b, c));
}

double point_diff(sagitta::Vec3 point, double y, double z) {
  return abs_max(std::abs(point.x), std::abs(point.y - y),
                 std::abs(point.z - z));
}

double direction_diff(sagitta::Vec3 direction, double y, double z) {
  return abs_max(std::abs(direction.x), std::abs(direction.y - y),
                 std::abs(direction.z - z));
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

  std::printf("VAL-L5-001 l5_reference_design_analytic\n");
  output += "VAL-L5-001 l5_reference_design_analytic\n";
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

  constexpr double radius_cm = 5.0;
  constexpr double thickness_cm = 5.0;
  constexpr double n = 1.0;
  constexpr double n_prime = 1.5;
  constexpr double n_after = 1.0;
  constexpr double curvature = 1.0 / 50.0;
  constexpr double curvature_2 = 0.0;
  constexpr double thickness_mm = 50.0;
  constexpr double field_deg = 0.0;
  constexpr double pupil_radius_mm = 10.0;
  constexpr double pupil_z_mm = -10.0;
  constexpr double pupil_y = 1.0;
  const double y0 = pupil_y * pupil_radius_mm;

  const Formula formula =
      closed_form(curvature, y0, pupil_z_mm, n, n_prime, thickness_mm, n_after);
  const sagitta::TwoSurfaceTrace got = sagitta::trace_meridional_two_surfaces(
      field_deg, pupil_y, pupil_radius_mm, pupil_z_mm, curvature, n, n_prime,
      thickness_mm, curvature_2, n_after);

  const char *status1 = surface_status(got.first.intersection.status,
                                       got.first.refraction.status);
  const char *status2 = surface_status(got.second_intersection.status,
                                       got.second_refraction.status);

  const double t1_diff = std::abs(got.first.intersection.t - formula.t1);
  const double p1_diff =
      point_diff(got.first.intersection.point, formula.p1y, formula.p1z);
  const double d1_diff =
      direction_diff(got.first.refraction.direction, formula.m1, formula.n1);
  const double y_diff = std::abs(got.at_second.origin.y - formula.p02y);
  const double z_diff = std::abs(got.at_second.origin.z - formula.p02z);
  const double transfer_d_diff =
      direction_diff(got.at_second.direction, formula.m1, formula.n1);
  const double t2_diff = std::abs(got.second_intersection.t - formula.t2);
  const double p2_diff =
      point_diff(got.second_intersection.point, formula.p2y, formula.p2z);
  const double d2_diff =
      direction_diff(got.second_refraction.direction, formula.m2, formula.n2);
  const double z_cross = -got.second_intersection.point.y *
                         got.second_refraction.direction.z /
                         got.second_refraction.direction.y;
  const double z_cross_diff = std::abs(z_cross - formula.z_cross);

  emit_line("inputs radius_cm %.17g thickness_cm %.17g n %.17g n_prime %.17g "
            "n_after %.17g curvature %.17g thickness_mm %.17g field_deg %.17g "
            "pupil_radius_mm %.17g pupil_z_mm %.17g Py %.17g\n",
            radius_cm, thickness_cm, n, n_prime, n_after, curvature,
            thickness_mm, field_deg, pupil_radius_mm, pupil_z_mm, pupil_y);
  emit_line("surface1 status %s t %.17g t_formula %.17g "
            "|t - t_formula| %.17g %s max|P - P_formula| %.17g %s "
            "max|d_prime - d_prime_formula| %.17g %s\n",
            status1, got.first.intersection.t, formula.t1, t1_diff, tolerance,
            p1_diff, tolerance, d1_diff, tolerance);
  emit_line("transfer |y - y_formula| %.17g %s |z - z_formula| %.17g %s "
            "max|d - d_formula| %.17g %s\n",
            y_diff, tolerance, z_diff, tolerance, transfer_d_diff, tolerance);
  emit_line("surface2 status %s t %.17g t_formula %.17g "
            "|t - t_formula| %.17g %s max|P - P_formula| %.17g %s "
            "max|d_prime - d_prime_formula| %.17g %s\n",
            status2, got.second_intersection.t, formula.t2, t2_diff, tolerance,
            p2_diff, tolerance, d2_diff, tolerance);
  emit_line("z_cross %.17g z_cross_formula %.17g "
            "|z_cross - z_cross_formula| %.17g %s\n",
            z_cross, formula.z_cross, z_cross_diff, tolerance);

  if (output.find("VAL-L5-001 l5_reference_design_analytic\n") ==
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
  if (count_text(output, "inputs radius_cm ") != 1) {
    std::printf("FAIL: missing inputs line\n");
    ++failures;
  }
  if (count_text(output, "surface1 status ") != 1) {
    std::printf("FAIL: missing surface 1 line\n");
    ++failures;
  }
  if (count_text(output, "transfer |y - y_formula| ") != 1) {
    std::printf("FAIL: missing transfer line\n");
    ++failures;
  }
  if (count_text(output, "surface2 status ") != 1) {
    std::printf("FAIL: missing surface 2 line\n");
    ++failures;
  }
  if (count_text(output, "\nz_cross ") != 1) {
    std::printf("FAIL: missing z_cross line\n");
    ++failures;
  }
  if (count_text(output, tolerance) != 10) {
    std::printf("FAIL: a regression bound line is missing\n");
    ++failures;
  }

  if (std::string(status1) != "refracted") {
    std::printf("FAIL: surface 1 status is %s\n", status1);
    ++failures;
  }
  if (std::string(status2) != "refracted") {
    std::printf("FAIL: surface 2 status is %s\n", status2);
    ++failures;
  }

  const double printed[] = {radius_cm,
                            thickness_cm,
                            n,
                            n_prime,
                            n_after,
                            curvature,
                            thickness_mm,
                            field_deg,
                            pupil_radius_mm,
                            pupil_z_mm,
                            pupil_y,
                            got.first.intersection.t,
                            formula.t1,
                            t1_diff,
                            p1_diff,
                            d1_diff,
                            y_diff,
                            z_diff,
                            transfer_d_diff,
                            got.second_intersection.t,
                            formula.t2,
                            t2_diff,
                            p2_diff,
                            d2_diff,
                            z_cross,
                            formula.z_cross,
                            z_cross_diff};
  for (double value : printed) {
    require_finite(failures, value);
  }

  const double x_components[] = {
      got.first.intersection.point.x, got.second_intersection.point.x,
      got.first.refraction.direction.x, got.second_refraction.direction.x};
  for (double component : x_components) {
    if (component != 0.0) {
      std::printf("FAIL: an x component is not 0\n");
      ++failures;
    }
  }

  if (formula.k1_negative) {
    std::printf("FAIL: closed form k1 < 0\n");
    ++failures;
  }
  if (formula.k2_negative) {
    std::printf("FAIL: closed form k2 < 0\n");
    ++failures;
  }
  if (formula.t1_nonpositive) {
    std::printf("FAIL: closed form t1 <= 0\n");
    ++failures;
  }
  if (formula.t2_nonpositive) {
    std::printf("FAIL: closed form t2 <= 0\n");
    ++failures;
  }
  if (formula.n1_zero) {
    std::printf("FAIL: closed form N1 = 0\n");
    ++failures;
  }
  if (formula.m2_zero) {
    std::printf("FAIL: closed form M2 = 0\n");
    ++failures;
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
