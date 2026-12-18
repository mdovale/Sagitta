// VAL-L4-001 in docs/VALIDATION.md is the spec of this test.
// Spot, path, and OPD expected values come from the VAL-M0-001
// axis-parallel closed form in this file, then from the plane and the
// sphere. The geometric MTF and the FFT MTF use this file's own sums.
// Those formulas do not call image_quality_meridional,
// trace_meridional_ray, intersect_sphere, or refract.

#include "sagitta/image_quality.hpp"
#include "sagitta_l4_image_quality_analytic_build_info.hpp"

#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <numbers>
#include <string>

namespace {

constexpr double nan = std::numeric_limits<double>::quiet_NaN();
constexpr double pi = std::numbers::pi_v<double>;
constexpr const char *tolerance = "(tolerance to be set by measurement)";

const char *status_name(sagitta::ImageQualityStatus status) {
  switch (status) {
  case sagitta::ImageQualityStatus::evaluated:
    return "refracted";
  case sagitta::ImageQualityStatus::not_refracted:
    return "not_refracted";
  case sagitta::ImageQualityStatus::no_sphere_hit:
    return "no_sphere_hit";
  }
  return "unknown";
}

std::complex<double> cis(double angle) {
  return std::exp(std::complex<double>(0.0, angle));
}

struct ClosedSample {
  bool refracted;
  bool sphere;
  double spot_x;
  double spot_y;
  double opl;
};

// VAL-M0-001 axis-parallel form at y0, then the plane z = z_formula and
// the sphere centred at (0, 0, z_formula) with the given radius.
ClosedSample closed_form(double y0, double z0, double curvature, double n,
                         double n_prime, double z_formula, double radius) {
  ClosedSample out{false, false, nan, nan, nan};
  const double mu = n / n_prime;
  const double a = 1.0 - curvature * curvature * y0 * y0;
  if (!(a > 0.0)) {
    return out;
  }
  const double sag = std::sqrt(a);
  const double z_s = curvature * y0 * y0 / (1.0 + sag);
  const double t = z_s - z0;
  if (!(t > 0.0)) {
    return out;
  }
  const double k = 1.0 - mu * mu * curvature * curvature * y0 * y0;
  if (k < 0.0) {
    return out;
  }
  const double g = std::sqrt(k) - mu * sag;
  const double dx = 0.0;
  const double dy = -curvature * y0 * g;
  const double dz = mu + sag * g;
  out.refracted = true;

  const double s_plane = (z_formula - z_s) / dz;
  out.spot_x = s_plane * dx;
  out.spot_y = y0 + s_plane * dy;

  const double vx = 0.0;
  const double vy = y0;
  const double vz = z_s - z_formula;
  const double quad_a = dx * dx + dy * dy + dz * dz;
  const double quad_b = vx * dx + vy * dy + vz * dz;
  const double quad_c = vx * vx + vy * vy + vz * vz - radius * radius;
  const double discriminant = quad_b * quad_b - quad_a * quad_c;
  if (!(discriminant >= 0.0) || !(quad_a > 0.0)) {
    return out;
  }
  const double root = std::sqrt(discriminant);
  const double s_minus = (-quad_b - root) / quad_a;
  const double s_plus = (-quad_b + root) / quad_a;
  const bool minus_ok = std::isfinite(s_minus) && s_minus >= 0.0;
  const bool plus_ok = std::isfinite(s_plus) && s_plus >= 0.0;
  if (!minus_ok && !plus_ok) {
    return out;
  }
  const double s_hit = (minus_ok && plus_ok)
                           ? (s_minus < s_plus ? s_minus : s_plus)
                           : (minus_ok ? s_minus : s_plus);
  out.sphere = true;
  out.opl = n * t + n_prime * s_hit;
  return out;
}

double geometric_divisor(const double *spot_y, int count) {
  std::complex<double> sum = 0.0;
  for (int j = 0; j < count; ++j) {
    sum += cis(0.0 * spot_y[j]);
  }
  return std::abs(sum);
}

double geometric_mtf(const double *spot_y, int count, double xi,
                     double divisor) {
  if (xi == 0.0) {
    return divisor / divisor;
  }
  std::complex<double> sum = 0.0;
  for (int j = 0; j < count; ++j) {
    sum += cis(xi * spot_y[j]);
  }
  return std::abs(sum) / divisor;
}

double fft_divisor(const double *opd, int count, double lambda_mm) {
  double psf_sum = 0.0;
  for (int k = 0; k < count; ++k) {
    std::complex<double> spectrum = 0.0;
    for (int n = 0; n < count; ++n) {
      const double phase = -2.0 * pi * opd[n] / lambda_mm;
      const double angle = 2.0 * pi * static_cast<double>(k) *
                           static_cast<double>(n) / static_cast<double>(count);
      spectrum += cis(phase) * cis(angle);
    }
    psf_sum += std::norm(spectrum);
  }
  return psf_sum;
}

double fft_mtf_at(const double *opd, int count, int q, double lambda_mm,
                  double divisor) {
  if (q == 0) {
    return divisor / divisor;
  }
  std::complex<double> sum = 0.0;
  for (int k = 0; k < count; ++k) {
    std::complex<double> spectrum = 0.0;
    for (int n = 0; n < count; ++n) {
      const double phase = -2.0 * pi * opd[n] / lambda_mm;
      const double angle = 2.0 * pi * static_cast<double>(k) *
                           static_cast<double>(n) / static_cast<double>(count);
      spectrum += cis(phase) * cis(angle);
    }
    const double harm = 2.0 * pi * static_cast<double>(q) *
                        static_cast<double>(k) / static_cast<double>(count);
    sum += std::norm(spectrum) * cis(harm);
  }
  return std::abs(sum) / divisor;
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

} // namespace

int main() {
  int failures = 0;
  std::string output;
  char line[1024];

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

  std::printf("VAL-L4-001 l4_image_quality_analytic\n");
  output += "VAL-L4-001 l4_image_quality_analytic\n";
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
    std::printf("compile command (%s): %s\n", entry.source, entry.command);
    std::snprintf(line, sizeof(line), "compile command (%s): %s\n",
                  entry.source, entry.command);
    output += line;
    ++compile_lines;
  }

  constexpr int count = 3;
  const double field_deg = 0.0;
  const double pupil_radius_mm = 10.0;
  const double pupil_z_mm = -10.0;
  const double pupil_y[count] = {-1.0, 0.0, 1.0};
  const double curvature = 1.0 / 50.0;
  const double n = 1.0;
  const double n_prime = 1.5;
  const double reference_z_mm = 10.0;
  const double wavelength_um = 0.5;
  const double geo_frequency[2] = {0.0, 1.0};
  const int fft_bin[2] = {0, 1};

  const double z_formula = n_prime / ((n_prime - n) * curvature);
  const double radius_formula = std::abs(z_formula - reference_z_mm);

  ClosedSample closed[count];
  double spot_y_formula[count];
  double opd_formula[count];
  int chief = -1;
  for (int i = 0; i < count; ++i) {
    const double y0 = pupil_y[i] * pupil_radius_mm;
    closed[i] = closed_form(y0, pupil_z_mm, curvature, n, n_prime, z_formula,
                            radius_formula);
    spot_y_formula[i] = closed[i].spot_y;
    if (pupil_y[i] == 0.0) {
      chief = i;
    }
  }
  const bool chief_ready =
      chief >= 0 && closed[chief].refracted && closed[chief].sphere;
  const double missing = std::numeric_limits<double>::quiet_NaN();
  const double chief_opl = chief_ready ? closed[chief].opl : missing;
  for (int i = 0; i < count; ++i) {
    opd_formula[i] = (closed[i].refracted && closed[i].sphere && chief_ready)
                         ? closed[i].opl - chief_opl
                         : missing;
  }

  sagitta::ImageSample samples[count]{};
  double geo_mtf[2]{};
  double fft_mtf[2]{};
  sagitta::ImageQualitySystem system{};
  const bool called = sagitta::image_quality_meridional(
      field_deg, pupil_y, pupil_radius_mm, pupil_z_mm, curvature, n, n_prime,
      reference_z_mm, wavelength_um, geo_frequency, fft_bin, samples, geo_mtf,
      fft_mtf, system);

  const double lambda_mm = wavelength_um * 1e-3;
  const double geo_div = geometric_divisor(spot_y_formula, count);
  const double fft_div = fft_divisor(opd_formula, count, lambda_mm);
  double geo_formula[2];
  double fft_formula[2];
  for (int i = 0; i < 2; ++i) {
    geo_formula[i] =
        geometric_mtf(spot_y_formula, count, geo_frequency[i], geo_div);
    fft_formula[i] =
        fft_mtf_at(opd_formula, count, fft_bin[i], lambda_mm, fft_div);
  }

  emit_line("inputs field_deg %.17g pupil_radius_mm %.17g pupil_z_mm %.17g "
            "Py %.17g %.17g %.17g curvature %.17g n %.17g n_prime %.17g "
            "reference_z_mm %.17g wavelength_um %.17g\n",
            field_deg, pupil_radius_mm, pupil_z_mm, pupil_y[0], pupil_y[1],
            pupil_y[2], curvature, n, n_prime, reference_z_mm, wavelength_um);

  const double z_diff = std::abs(system.z_image_mm - z_formula);
  emit_line("z_image %.17g z_formula %.17g |z_image - z_formula| %.17g %s\n",
            system.z_image_mm, z_formula, z_diff, tolerance);
  const double radius_diff = std::abs(system.radius_mm - radius_formula);
  emit_line("radius %.17g radius_formula %.17g |radius - radius_formula| "
            "%.17g %s\n",
            system.radius_mm, radius_formula, radius_diff, tolerance);

  double spot_x_diff[count];
  double spot_y_diff[count];
  double opd_diff[count];
  for (int i = 0; i < count; ++i) {
    spot_x_diff[i] = std::abs(samples[i].spot_x_mm - closed[i].spot_x);
    spot_y_diff[i] = std::abs(samples[i].spot_y_mm - closed[i].spot_y);
    opd_diff[i] = std::abs(samples[i].opd_mm - opd_formula[i]);
    emit_line("sample Py %.17g status %s spot_x %.17g spot_y %.17g "
              "spot_x_formula %.17g spot_y_formula %.17g opd %.17g "
              "opd_formula %.17g\n",
              pupil_y[i], status_name(samples[i].status), samples[i].spot_x_mm,
              samples[i].spot_y_mm, closed[i].spot_x, closed[i].spot_y,
              samples[i].opd_mm, opd_formula[i]);
    emit_line("|spot_x - spot_x_formula| %.17g %s\n", spot_x_diff[i],
              tolerance);
    emit_line("|spot_y - spot_y_formula| %.17g %s\n", spot_y_diff[i],
              tolerance);
    emit_line("|opd - opd_formula| %.17g %s\n", opd_diff[i], tolerance);
  }

  double geo_diff[2];
  double fft_diff[2];
  for (int i = 0; i < 2; ++i) {
    geo_diff[i] = std::abs(geo_mtf[i] - geo_formula[i]);
    emit_line("geo xi %.17g mtf %.17g mtf_formula %.17g "
              "|mtf - mtf_formula| %.17g %s\n",
              geo_frequency[i], geo_mtf[i], geo_formula[i], geo_diff[i],
              tolerance);
  }
  for (int i = 0; i < 2; ++i) {
    fft_diff[i] = std::abs(fft_mtf[i] - fft_formula[i]);
    emit_line("fft q %d mtf %.17g mtf_formula %.17g "
              "|mtf - mtf_formula| %.17g %s\n",
              fft_bin[i], fft_mtf[i], fft_formula[i], fft_diff[i], tolerance);
  }

  if (!called) {
    std::printf("FAIL: image_quality_meridional returned false\n");
    ++failures;
  }
  if (output.find("VAL-L4-001 l4_image_quality_analytic\n") ==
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
  if (count_text(output, "inputs field_deg ") != 1) {
    std::printf("FAIL: missing inputs line\n");
    ++failures;
  }
  if (output.find("z_image ") == std::string::npos) {
    std::printf("FAIL: missing z_image line\n");
    ++failures;
  }
  if (output.find("radius ") == std::string::npos) {
    std::printf("FAIL: missing radius line\n");
    ++failures;
  }
  if (count_text(output, "sample Py ") != count) {
    std::printf("FAIL: missing sample line\n");
    ++failures;
  }
  if (count_text(output, "|spot_x - spot_x_formula| ") != count ||
      count_text(output, "|spot_y - spot_y_formula| ") != count ||
      count_text(output, "|opd - opd_formula| ") != count) {
    std::printf("FAIL: missing sample difference line\n");
    ++failures;
  }
  if (count_text(output, "geo xi ") != 2) {
    std::printf("FAIL: missing geometric MTF line\n");
    ++failures;
  }
  if (count_text(output, "fft q ") != 2) {
    std::printf("FAIL: missing FFT MTF line\n");
    ++failures;
  }

  const double printed[] = {
      field_deg,  pupil_radius_mm, pupil_z_mm,       pupil_y[0],
      pupil_y[1], pupil_y[2],      curvature,        n,
      n_prime,    reference_z_mm,  wavelength_um,    system.z_image_mm,
      z_formula,  z_diff,          system.radius_mm, radius_formula,
      radius_diff};
  for (double value : printed) {
    if (!std::isfinite(value)) {
      std::printf("FAIL: a printed value is not finite\n");
      ++failures;
      break;
    }
  }
  for (int i = 0; i < count; ++i) {
    if (samples[i].status != sagitta::ImageQualityStatus::evaluated) {
      std::printf("FAIL: sample status is %s\n",
                  status_name(samples[i].status));
      ++failures;
    }
    if (!closed[i].refracted) {
      std::printf("FAIL: closed form is not refracted\n");
      ++failures;
    }
    if (!closed[i].sphere) {
      std::printf("FAIL: reference sphere has no s >= 0\n");
      ++failures;
    }
    const double values[] = {pupil_y[i],           samples[i].spot_x_mm,
                             samples[i].spot_y_mm, closed[i].spot_x,
                             closed[i].spot_y,     samples[i].opd_mm,
                             opd_formula[i],       spot_x_diff[i],
                             spot_y_diff[i],       opd_diff[i]};
    for (double value : values) {
      if (!std::isfinite(value)) {
        std::printf("FAIL: a printed sample value is not finite\n");
        ++failures;
        break;
      }
    }
  }
  if (chief < 0 || samples[chief].opd_mm != 0.0) {
    std::printf("FAIL: chief sample OPD is not 0\n");
    ++failures;
  }
  if (!(std::isfinite(geo_div) && geo_div > 0.0) ||
      !(std::isfinite(fft_div) && fft_div > 0.0)) {
    std::printf("FAIL: a normalization divisor is not finite and greater "
                "than 0\n");
    ++failures;
  }
  if (geo_mtf[0] != 1.0 || geo_formula[0] != 1.0 || fft_mtf[0] != 1.0 ||
      fft_formula[0] != 1.0) {
    std::printf("FAIL: a zero-frequency MTF is not 1\n");
    ++failures;
  }
  for (int i = 0; i < 2; ++i) {
    const double values[] = {geo_frequency[i], geo_mtf[i], geo_formula[i],
                             geo_diff[i],      fft_mtf[i], fft_formula[i],
                             fft_diff[i]};
    for (double value : values) {
      if (!std::isfinite(value)) {
        std::printf("FAIL: a printed MTF value is not finite\n");
        ++failures;
        break;
      }
    }
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
