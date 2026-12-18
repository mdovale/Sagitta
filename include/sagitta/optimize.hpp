#ifndef SAGITTA_OPTIMIZE_HPP
#define SAGITTA_OPTIMIZE_HPP

#include <span>

namespace sagitta {

// Searches the first-surface curvature of one plano-convex lens. The
// second surface is the plane, curvature 0, fixed inside the function.
// Each evaluation calls trace_meridional_two_surfaces. Returns false,
// and writes nothing, when iterations < 1, when curvature_hi <=
// curvature_lo, or when sample_curvatures.size() is not iterations + 2.
struct PlanoCurvatureSearch {
  double curvature;
  double merit;
  double bracket_lo;
  double bracket_hi;
  int evaluations;
};

[[nodiscard]] bool optimize_plano_curvature(
    double curvature_lo, double curvature_hi, int iterations,
    double target_direction_y, double field_deg, double pupil_y,
    double pupil_radius_mm, double pupil_z_mm, double n, double n_prime,
    double thickness_mm, double n_after, std::span<double> sample_curvatures,
    PlanoCurvatureSearch &out) noexcept;

} // namespace sagitta

#endif
