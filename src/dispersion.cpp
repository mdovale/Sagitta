#include "sagitta/dispersion.hpp"

#include <cmath>
#include <limits>

namespace sagitta {
namespace {

// Formula 1, PROV-0015, with the seven PROV-0016 coefficients in file
// order. Each decimal is the nearest fp64 value of that text. There is
// no eighth coefficient.
constexpr double c1 = 0.0;
constexpr double c2 = 0.6961663;
constexpr double c3 = 0.0684043;
constexpr double c4 = 0.4079426;
constexpr double c5 = 0.1162414;
constexpr double c6 = 0.8974794;
constexpr double c7 = 9.896161;
constexpr double lambda_min_um = 0.21;
constexpr double lambda_max_um = 6.7;

double sellmeier_n2(double lambda) {
  const double l2 = lambda * lambda;
  return 1.0 + c1 + (c2 * l2) / (l2 - (c3 * c3)) +
         (c4 * l2) / (l2 - (c5 * c5)) + (c6 * l2) / (l2 - (c7 * c7));
}

} // namespace

Dispersion fused_silica_malitson(double wavelength_um) noexcept {
  if (!std::isfinite(wavelength_um) || wavelength_um < lambda_min_um ||
      wavelength_um > lambda_max_um) {
    return {DispersionStatus::out_of_range,
            std::numeric_limits<double>::quiet_NaN()};
  }
  return {DispersionStatus::evaluated, std::sqrt(sellmeier_n2(wavelength_um))};
}

} // namespace sagitta
