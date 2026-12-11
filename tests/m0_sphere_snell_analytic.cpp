// VAL-M0-001 in docs/VALIDATION.md is the spec of this test. Expected values
// come from the closed forms there, computed here without library code.

#include "glass/intersect.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <string_view>

namespace {

using glass::IntersectionStatus;
using glass::Vec3;

constexpr double z0 = -10.0;

enum class Status { refracted, tir, miss };

const char *to_string(Status status) {
  switch (status) {
  case Status::refracted:
    return "refracted";
  case Status::tir:
    return "TIR";
  case Status::miss:
    return "miss";
  }
  return "unknown";
}

const char *to_string(IntersectionStatus status) {
  return status == IntersectionStatus::hit ? "hit" : "miss";
}

struct Expected {
  IntersectionStatus status;
  double t;
  Vec3 point;
  Vec3 normal;
};

constexpr double nan = std::numeric_limits<double>::quiet_NaN();
constexpr Expected expected_miss{
    IntersectionStatus::miss, nan, {nan, nan, nan}, {nan, nan, nan}};

Expected axis_parallel(double c, double y0) {
  const double a = 1.0 - c * c * y0 * y0;
  if (a <= 0.0) {
    return expected_miss;
  }
  const double s = std::sqrt(a);
  const double z_s = c * y0 * y0 / (1.0 + s);
  const double t = z_s - z0;
  if (t <= 0.0) {
    return expected_miss;
  }
  return {IntersectionStatus::hit, t, {0.0, y0, z_s}, {0.0, -c * y0, s}};
}

Expected centre_aimed(double r, Vec3 centre, Vec3 d, double distance) {
  return {IntersectionStatus::hit,
          distance - r,
          {centre.x - r * d.x, centre.y - r * d.y, centre.z - r * d.z},
          d};
}

Expected plane(double y0, Vec3 d) {
  const double t = -z0 / d.z;
  return {
      IntersectionStatus::hit, t, {0.0, y0 + t * d.y, 0.0}, {0.0, 0.0, 1.0}};
}

struct SubCase {
  char id;
  const char *name;
  double c;
  double y0;
  Vec3 d;
  double n;
  double n_prime;
  Status status;
  Expected expected;
};

std::array<SubCase, 7> make_sub_cases() {
  constexpr Vec3 axis{0.0, 0.0, 1.0};

  const double c_c = 1.0 / 50.0;
  const double y0_c = 10.0;
  const double r = 50.0;
  const Vec3 centre{0.0, 0.0, 50.0};
  const Vec3 v{centre.x - 0.0, centre.y - y0_c, centre.z - z0};
  const double norm_v = std::sqrt(v.y * v.y + v.z * v.z);
  const Vec3 d_c{v.x / norm_v, v.y / norm_v, v.z / norm_v};

  const Vec3 d_d{0.0, 0.6, 0.8};

  return {{
      {'A', "convex", 1.0 / 50.0, 10.0, axis, 1.0, 1.5, Status::refracted,
       axis_parallel(1.0 / 50.0, 10.0)},
      {'B', "concave", -1.0 / 50.0, 10.0, axis, 1.0, 1.5, Status::refracted,
       axis_parallel(-1.0 / 50.0, 10.0)},
      {'C', "centre-aimed", c_c, y0_c, d_c, 1.0, 1.5, Status::refracted,
       centre_aimed(r, centre, d_c, norm_v)},
      {'D', "plane", 0.0, 10.0, d_d, 1.0, 1.5, Status::refracted,
       plane(10.0, d_d)},
      {'E', "TIR", 1.0 / 50.0, 40.0, axis, 1.5, 1.0, Status::tir,
       axis_parallel(1.0 / 50.0, 40.0)},
      {'F', "miss", 1.0 / 50.0, 60.0, axis, 1.0, 1.5, Status::miss,
       axis_parallel(1.0 / 50.0, 60.0)},
      {'G', "small curvature", 1e-8, 10.0, axis, 1.0, 1.5, Status::refracted,
       axis_parallel(1e-8, 10.0)},
  }};
}

double max_abs_diff(Vec3 a, Vec3 b) {
  return std::max(
      {std::abs(a.x - b.x), std::abs(a.y - b.y), std::abs(a.z - b.z)});
}

// Prints one error and reports whether it is finite (VAL-M0-001 condition 3).
bool report(const char *label, double value) {
  std::printf("  %-26s %.3e\n", label, value);
  if (!std::isfinite(value)) {
    std::printf("  FAIL: %s is not finite\n", label);
    return false;
  }
  return true;
}

} // namespace

int main() {
  int failures = 0;
  std::string reported;

  std::printf("VAL-M0-001 m0_sphere_snell_analytic\n");
  std::printf("refraction: not implemented; d' errors and the refracted or "
              "TIR status are not reported\n");

  for (const SubCase &sc : make_sub_cases()) {
    reported += sc.id;
    const IntersectionStatus want = sc.status == Status::miss
                                        ? IntersectionStatus::miss
                                        : IntersectionStatus::hit;
    const glass::Intersection got =
        glass::intersect_sphere(sc.c, {0.0, sc.y0, z0}, sc.d);

    std::printf("sub-case %c (%s): expected %s (intersection %s), returned "
                "intersection %s\n",
                sc.id, sc.name, to_string(sc.status), to_string(want),
                to_string(got.status));

    if (sc.expected.status != want) {
      std::printf("  FAIL: closed form gives intersection %s\n",
                  to_string(sc.expected.status));
      ++failures;
      continue;
    }
    if (got.status != want) {
      std::printf("  FAIL: status mismatch\n");
      ++failures;
      continue;
    }
    if (want == IntersectionStatus::hit) {
      bool finite = report("|t - t_exp| (mm)", std::abs(got.t - sc.expected.t));
      finite &= report("max|P - P_exp| (mm)",
                       max_abs_diff(got.point, sc.expected.point));
      finite &= report("max|n - n_exp|",
                       max_abs_diff(got.normal, sc.expected.normal));
      if (!finite) {
        ++failures;
      }
      std::printf("  refraction: not implemented\n");
    }
  }

  for (const char id : std::string_view{"ABCDEFG"}) {
    if (reported.find(id) == std::string::npos) {
      std::printf("FAIL: sub-case %c missing\n", id);
      ++failures;
    }
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
