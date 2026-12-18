#include "sagitta/optimize.hpp"

#include "sagitta/transfer.hpp"

#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace sagitta {
namespace {

constexpr double nan = std::numeric_limits<double>::quiet_NaN();

double merit_at(double curvature, double target_direction_y, double field_deg,
                double pupil_y, double pupil_radius_mm, double pupil_z_mm,
                double n, double n_prime, double thickness_mm,
                double n_after) noexcept {
  const TwoSurfaceTrace traced = trace_meridional_two_surfaces(
      field_deg, pupil_y, pupil_radius_mm, pupil_z_mm, curvature, n, n_prime,
      thickness_mm, 0.0, n_after);
  if (traced.first.intersection.status != IntersectionStatus::hit ||
      traced.first.refraction.status != RefractionStatus::refracted ||
      traced.second_intersection.status != IntersectionStatus::hit ||
      traced.second_refraction.status != RefractionStatus::refracted) {
    return nan;
  }
  const double delta =
      traced.second_refraction.direction.y - target_direction_y;
  return delta * delta;
}

// A finite merit beats a non-finite merit. Equal finite merits keep the
// smaller curvature. A NaN comparison is false, so this is written out.
bool better_sample(double merit, double curvature, double best_merit,
                   double best_curvature) noexcept {
  const bool finite = std::isfinite(merit);
  const bool best_finite = std::isfinite(best_merit);
  if (finite != best_finite) {
    return finite;
  }
  if (finite) {
    return merit < best_merit ||
           (merit == best_merit && curvature < best_curvature);
  }
  return curvature < best_curvature;
}

} // namespace

bool optimize_plano_curvature(double curvature_lo, double curvature_hi,
                              int iterations, double target_direction_y,
                              double field_deg, double pupil_y,
                              double pupil_radius_mm, double pupil_z_mm,
                              double n, double n_prime, double thickness_mm,
                              double n_after,
                              std::span<double> sample_curvatures,
                              PlanoCurvatureSearch &out) noexcept {
  if (iterations < 1 || curvature_hi <= curvature_lo ||
      sample_curvatures.size() != static_cast<std::size_t>(iterations) + 2) {
    return false;
  }

  std::vector<double> merits(sample_curvatures.size());
  // Positive root of rho^2 + rho - 1 = 0. Then 1 - rho = rho^2.
  const double rho = (std::sqrt(5.0) - 1.0) / 2.0;
  double a = curvature_lo;
  double b = curvature_hi;
  double h = b - a;
  const auto merit = [&](double curvature) noexcept {
    return merit_at(curvature, target_direction_y, field_deg, pupil_y,
                    pupil_radius_mm, pupil_z_mm, n, n_prime, thickness_mm,
                    n_after);
  };

  double c = a + (1.0 - rho) * h;
  double fc = merit(c);
  double d = a + rho * h;
  double fd = merit(d);
  sample_curvatures[0] = c;
  sample_curvatures[1] = d;
  merits[0] = fc;
  merits[1] = fd;

  std::size_t next = 2;
  for (int step = 0; step < iterations; ++step) {
    if (fc <= fd) {
      b = d;
      d = c;
      fd = fc;
      h = b - a;
      c = a + (1.0 - rho) * h;
      fc = merit(c);
      sample_curvatures[next] = c;
      merits[next] = fc;
    } else {
      a = c;
      c = d;
      fc = fd;
      h = b - a;
      d = a + rho * h;
      fd = merit(d);
      sample_curvatures[next] = d;
      merits[next] = fd;
    }
    ++next;
  }

  bool found = false;
  double best_curvature = 0.0;
  double best_merit = 0.0;
  for (std::size_t i = 0; i < sample_curvatures.size(); ++i) {
    const double sample = sample_curvatures[i];
    if (!(sample >= a) || !(sample <= b)) {
      continue;
    }
    if (!found ||
        better_sample(merits[i], sample, best_merit, best_curvature)) {
      found = true;
      best_curvature = sample;
      best_merit = merits[i];
    }
  }
  if (!found) {
    best_curvature = c;
    best_merit = fc;
  }

  out.curvature = best_curvature;
  out.merit = best_merit;
  out.bracket_lo = a;
  out.bracket_hi = b;
  out.evaluations = 2 + iterations;
  return true;
}

} // namespace sagitta
