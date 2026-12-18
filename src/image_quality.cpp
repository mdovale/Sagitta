#include "sagitta/image_quality.hpp"

#include "sagitta/fan.hpp"

#include "vec3_ops.hpp"

#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>

namespace sagitta {
namespace {

using detail::dot;

constexpr double nan = std::numeric_limits<double>::quiet_NaN();
constexpr double pi = std::numbers::pi_v<double>;

std::complex<double> cis(double angle) {
  return std::exp(std::complex<double>(0.0, angle));
}

ImageSample blank(ImageQualityStatus status) { return {status, nan, nan, nan}; }

// Smallest s >= 0 on |P + s d' - C|^2 = R^2. d' is not renormalized.
// A = d'·d', B = (P - C)·d', Cq = |P - C|^2 - R^2,
// A s^2 + 2 B s + Cq = 0, so s = [-B ± sqrt(B^2 - A Cq)] / A.
bool smallest_nonnegative_s(Vec3 point, Vec3 direction, double z_image,
                            double radius, double &s_hit) {
  const Vec3 offset{point.x, point.y, point.z - z_image};
  const double a = dot(direction, direction);
  const double b = dot(offset, direction);
  const double c_term = dot(offset, offset) - radius * radius;
  const double discriminant = b * b - a * c_term;
  if (!(discriminant >= 0.0) || !(a > 0.0)) {
    return false;
  }
  const double root = std::sqrt(discriminant);
  const double s_minus = (-b - root) / a;
  const double s_plus = (-b + root) / a;
  const bool minus_ok = std::isfinite(s_minus) && s_minus >= 0.0;
  const bool plus_ok = std::isfinite(s_plus) && s_plus >= 0.0;
  if (minus_ok && plus_ok) {
    s_hit = s_minus < s_plus ? s_minus : s_plus;
    return true;
  }
  if (minus_ok) {
    s_hit = s_minus;
    return true;
  }
  if (plus_ok) {
    s_hit = s_plus;
    return true;
  }
  return false;
}

// opd_mm holds the optical path until the chief path is subtracted.
ImageSample trace_sample(double field_deg, double pupil_y,
                         double pupil_radius_mm, double pupil_z_mm,
                         double curvature, double n, double n_prime,
                         double z_image, double radius) {
  const TracedMeridionalRay traced = trace_meridional_ray(
      field_deg, pupil_y, pupil_radius_mm, pupil_z_mm, curvature, n, n_prime);
  if (traced.intersection.status != IntersectionStatus::hit ||
      traced.refraction.status != RefractionStatus::refracted) {
    return blank(ImageQualityStatus::not_refracted);
  }

  const Vec3 point = traced.intersection.point;
  const Vec3 direction = traced.refraction.direction;
  double s = nan;
  if (!smallest_nonnegative_s(point, direction, z_image, radius, s)) {
    return blank(ImageQualityStatus::no_sphere_hit);
  }

  const double s_plane = (z_image - point.z) / direction.z;
  const double spot_x = point.x + s_plane * direction.x;
  const double spot_y = point.y + s_plane * direction.y;
  const double opl = n * traced.intersection.t + n_prime * s;
  return {ImageQualityStatus::evaluated, spot_x, spot_y, opl};
}

} // namespace

bool image_quality_meridional(
    double field_deg, std::span<const double> pupil_y, double pupil_radius_mm,
    double pupil_z_mm, double curvature, double n, double n_prime,
    double reference_z_mm, double wavelength_um,
    std::span<const double> geo_frequency_per_mm, std::span<const int> fft_bin,
    std::span<ImageSample> samples, std::span<double> geo_mtf,
    std::span<double> fft_mtf, ImageQualitySystem &system) noexcept {
  if (samples.size() != pupil_y.size() ||
      geo_mtf.size() != geo_frequency_per_mm.size() ||
      fft_mtf.size() != fft_bin.size()) {
    return false;
  }

  const double z_image = n_prime / ((n_prime - n) * curvature);
  const double radius = std::abs(z_image - reference_z_mm);
  system.z_image_mm = z_image;
  system.radius_mm = radius;

  std::size_t chief = pupil_y.size();
  for (std::size_t i = 0; i < pupil_y.size(); ++i) {
    samples[i] =
        trace_sample(field_deg, pupil_y[i], pupil_radius_mm, pupil_z_mm,
                     curvature, n, n_prime, z_image, radius);
    if (chief == pupil_y.size() && pupil_y[i] == 0.0 &&
        samples[i].status == ImageQualityStatus::evaluated) {
      chief = i;
    }
  }

  const bool have_chief = chief < pupil_y.size();
  const double chief_opl = have_chief ? samples[chief].opd_mm : nan;
  for (std::size_t i = 0; i < samples.size(); ++i) {
    if (samples[i].status != ImageQualityStatus::evaluated) {
      continue;
    }
    samples[i].opd_mm = have_chief ? samples[i].opd_mm - chief_opl : nan;
  }

  std::complex<double> geo_at_zero = 0.0;
  for (std::size_t j = 0; j < samples.size(); ++j) {
    geo_at_zero += cis(0.0 * samples[j].spot_y_mm);
  }
  const double geo_divisor = std::abs(geo_at_zero);
  for (std::size_t i = 0; i < geo_frequency_per_mm.size(); ++i) {
    const double xi = geo_frequency_per_mm[i];
    if (xi == 0.0) {
      geo_mtf[i] = geo_divisor / geo_divisor;
      continue;
    }
    std::complex<double> sum = 0.0;
    for (std::size_t j = 0; j < samples.size(); ++j) {
      sum += cis(xi * samples[j].spot_y_mm);
    }
    geo_mtf[i] = std::abs(sum) / geo_divisor;
  }

  // Direct DFT of the pupil amplitudes. No FFT library.
  const double lambda_mm = wavelength_um * 1e-3;
  const std::size_t n_pupil = samples.size();
  const auto pupil_amplitude = [&](std::size_t index) {
    return cis(-2.0 * pi * samples[index].opd_mm / lambda_mm);
  };
  const auto spectrum = [&](std::size_t bin) {
    std::complex<double> sum = 0.0;
    for (std::size_t index = 0; index < n_pupil; ++index) {
      const double angle = 2.0 * pi * static_cast<double>(bin) *
                           static_cast<double>(index) /
                           static_cast<double>(n_pupil);
      sum += pupil_amplitude(index) * cis(angle);
    }
    return sum;
  };
  const auto psf = [&](std::size_t bin) { return std::norm(spectrum(bin)); };

  double psf_sum = 0.0;
  for (std::size_t bin = 0; bin < n_pupil; ++bin) {
    psf_sum += psf(bin);
  }
  for (std::size_t i = 0; i < fft_bin.size(); ++i) {
    const int q = fft_bin[i];
    if (q == 0) {
      fft_mtf[i] = psf_sum / psf_sum;
      continue;
    }
    std::complex<double> sum = 0.0;
    for (std::size_t bin = 0; bin < n_pupil; ++bin) {
      const double angle = 2.0 * pi * static_cast<double>(q) *
                           static_cast<double>(bin) /
                           static_cast<double>(n_pupil);
      sum += psf(bin) * cis(angle);
    }
    fft_mtf[i] = std::abs(sum) / psf_sum;
  }
  return true;
}

} // namespace sagitta
