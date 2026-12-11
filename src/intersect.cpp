#include "glass/intersect.hpp"

#include <cmath>
#include <limits>

namespace glass {
namespace {

double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

Vec3 point_at(Vec3 origin, Vec3 direction, double t) {
  return {origin.x + t * direction.x, origin.y + t * direction.y,
          origin.z + t * direction.z};
}

} // namespace

Intersection intersect_sphere(double curvature, Vec3 origin,
                              Vec3 direction) noexcept {
  constexpr double nan = std::numeric_limits<double>::quiet_NaN();
  constexpr Intersection miss{
      IntersectionStatus::miss, nan, {nan, nan, nan}, {nan, nan, nan}};

  const double c = curvature;
  // c t^2 - 2 b t + f0 = 0
  const double f0 = c * dot(origin, origin) - 2.0 * origin.z;
  const double b = direction.z - c * dot(origin, direction);
  const double discriminant = b * b - c * f0;
  if (discriminant < 0.0) {
    return miss;
  }

  // q takes the sign of b, so b and the root never cancel. The roots are f0/q
  // and q/c, whose product is f0/c; f0/q stays finite as c -> 0.
  const double root = std::sqrt(discriminant);
  const double q = b >= 0.0 ? b + root : b - root;
  double candidates[2];
  int count = 0;
  if (q != 0.0) {
    candidates[count++] = f0 / q;
  }
  if (c != 0.0) {
    candidates[count++] = q / c;
  }

  bool found = false;
  double t_hit = 0.0;
  for (int i = 0; i < count; ++i) {
    const double t = candidates[i];
    if (!(t > 0.0) || (found && t >= t_hit)) {
      continue;
    }
    if (1.0 - c * point_at(origin, direction, t).z > 0.0) {
      found = true;
      t_hit = t;
    }
  }
  if (!found) {
    return miss;
  }

  const Vec3 p = point_at(origin, direction, t_hit);
  return {
      IntersectionStatus::hit, t_hit, p, {-c * p.x, -c * p.y, 1.0 - c * p.z}};
}

} // namespace glass
