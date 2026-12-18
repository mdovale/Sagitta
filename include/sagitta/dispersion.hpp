#ifndef SAGITTA_DISPERSION_HPP
#define SAGITTA_DISPERSION_HPP

namespace sagitta {

enum class DispersionStatus { evaluated, out_of_range };

// On out_of_range, n is NaN. On evaluated, n is finite and greater than 0.
struct Dispersion {
  DispersionStatus status;
  double n;
};

// Real refractive index of fused silica at the Malitson condition,
// VAL-L2-001. wavelength_um is in micrometres. A finite wavelength is
// evaluated on 0.21 <= wavelength_um <= 6.7 and is out_of_range outside
// that closed interval. A non-finite wavelength is out_of_range.
// Temperature is not an argument. This function does not trace a ray.
[[nodiscard]] Dispersion fused_silica_malitson(double wavelength_um) noexcept;

} // namespace sagitta

#endif
