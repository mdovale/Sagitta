#include "sagitta/intersect_adjoint.hpp"

#include "vec3_ops.hpp"

#include <cmath>
#include <limits>

namespace sagitta {
namespace {

using detail::dot;

Vec3 point_at(Vec3 origin, Vec3 direction, double t) {
  return {origin.x + t * direction.x, origin.y + t * direction.y,
          origin.z + t * direction.z};
}

} // namespace

SphereCurvatureAdjoint intersect_sphere_dt_dc(double curvature, Vec3 origin,
                                              Vec3 direction) noexcept {
  constexpr double nan = std::numeric_limits<double>::quiet_NaN();
  const SphereCurvatureAdjoint miss{IntersectionStatus::miss, nan};

  const double c = curvature;
  const double r2 = dot(origin, origin);
  const double pd = dot(origin, direction);
  // c t^2 - 2 b t + f0 = 0, the same intermediates as intersect_sphere.
  const double f0 = c * r2 - 2.0 * origin.z;
  const double b = direction.z - c * pd;
  const double discriminant = b * b - c * f0;
  if (discriminant < 0.0) {
    return miss;
  }

  const double root = std::sqrt(discriminant);
  const double q = b >= 0.0 ? b + root : b - root;
  const double sign = b >= 0.0 ? 1.0 : -1.0;

  enum class SelectedRoot { none, f0_over_q, q_over_c };
  struct Candidate {
    SelectedRoot which;
    double t;
  };
  Candidate candidates[2];
  int count = 0;
  if (q != 0.0) {
    candidates[count++] = {SelectedRoot::f0_over_q, f0 / q};
  }
  if (c != 0.0) {
    candidates[count++] = {SelectedRoot::q_over_c, q / c};
  }

  SelectedRoot selected = SelectedRoot::none;
  double t_hit = 0.0;
  for (int i = 0; i < count; ++i) {
    const double t = candidates[i].t;
    if (!(t > 0.0) || (selected != SelectedRoot::none && t >= t_hit)) {
      continue;
    }
    if (1.0 - c * point_at(origin, direction, t).z > 0.0) {
      selected = candidates[i].which;
      t_hit = t;
    }
  }
  if (selected == SelectedRoot::none) {
    return miss;
  }

  // Reverse sweep of the selected root. The seed on t is 1. The seeds
  // on the intersection point and the normal are 0. The comparisons
  // above are locally constant and are not differentiated.
  double c_bar = 0.0;
  double f0_bar = 0.0;
  double b_bar = 0.0;
  double q_bar = 0.0;
  if (selected == SelectedRoot::f0_over_q) {
    // t = f0 / q
    f0_bar = 1.0 / q;
    q_bar = -f0 / (q * q);
  } else {
    // t = q / c
    q_bar = 1.0 / c;
    c_bar = -q / (c * c);
  }

  // q = b + sign * root, and sign is locally constant.
  b_bar = q_bar;
  const double root_bar = q_bar * sign;

  // root = sqrt(discriminant)
  const double discriminant_bar = root_bar / (2.0 * root);

  // discriminant = b * b - c * f0
  b_bar += 2.0 * b * discriminant_bar;
  c_bar += -f0 * discriminant_bar;
  f0_bar += -c * discriminant_bar;

  // b = direction.z - c * pd
  c_bar += -pd * b_bar;

  // f0 = c * r2 - 2 * origin.z
  c_bar += r2 * f0_bar;

  return {IntersectionStatus::hit, c_bar};
}

} // namespace sagitta
