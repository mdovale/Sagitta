#ifndef SAGITTA_IMAGE_QUALITY_HPP
#define SAGITTA_IMAGE_QUALITY_HPP

#include <span>

namespace sagitta {

enum class ImageQualityStatus { evaluated, not_refracted, no_sphere_hit };

struct ImageSample {
  ImageQualityStatus status;
  double spot_x_mm;
  double spot_y_mm;
  double opd_mm; // chief sample is +0 when evaluated
};

struct ImageQualitySystem {
  double z_image_mm;
  double radius_mm;
};

// One sample per pupil_y, one geometric MTF per frequency, one FFT MTF
// per bin. Returns false, and writes nothing, when a span length does
// not match. frequencies are in radians per mm. FFT bins are indices
// into a transform of length pupil_y.size().
[[nodiscard]] bool image_quality_meridional(
    double field_deg, std::span<const double> pupil_y, double pupil_radius_mm,
    double pupil_z_mm, double curvature, double n, double n_prime,
    double reference_z_mm, double wavelength_um,
    std::span<const double> geo_frequency_per_mm, std::span<const int> fft_bin,
    std::span<ImageSample> samples, std::span<double> geo_mtf,
    std::span<double> fft_mtf, ImageQualitySystem &system) noexcept;

} // namespace sagitta

#endif
