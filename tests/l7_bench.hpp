// Shared VAL-L7-001 loop. docs/VALIDATION.md is the spec. The launches are
// the existing single-ray kernels. The optical lines are VAL-M1-001.

#ifndef SAGITTA_L7_BENCH_HPP
#define SAGITTA_L7_BENCH_HPP

#include "m1_parity.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>

namespace l7_bench {

// Workload inputs. They are not tolerances and they are not a speed.
inline constexpr int launches_per_repetition = 7;
inline constexpr int warmup_repetitions = 1;
inline constexpr int timed_repetitions = 3;

static_assert(launches_per_repetition == 7);
static_assert(warmup_repetitions == 1);
static_assert(timed_repetitions == 3);
static_assert(std::chrono::steady_clock::is_steady);
static_assert(std::is_integral_v<std::chrono::steady_clock::rep>);

using Tick = std::chrono::steady_clock::rep;

struct StoredLaunch {
  bool ok = false;
  sagitta::SphereTrace trace{};
  char error[512]{};
};

inline void print_tick(Tick ticks) {
  if constexpr (std::is_signed_v<Tick>) {
    static_assert(std::numeric_limits<Tick>::digits <=
                  std::numeric_limits<long long>::digits);
    std::printf("%lld", static_cast<long long>(ticks));
  } else {
    static_assert(std::numeric_limits<Tick>::digits <=
                  std::numeric_limits<unsigned long long>::digits);
    std::printf("%llu", static_cast<unsigned long long>(ticks));
  }
}

inline bool negative_tick(Tick ticks) {
  if constexpr (std::is_signed_v<Tick>) {
    return ticks < Tick{0};
  } else {
    return false;
  }
}

inline void print_clock() {
  std::printf("clock std::chrono::steady_clock is_steady %d period_num %lld "
              "period_den %lld\n",
              std::chrono::steady_clock::is_steady ? 1 : 0,
              static_cast<long long>(std::chrono::steady_clock::period::num),
              static_cast<long long>(std::chrono::steady_clock::period::den));
}

// The two now() calls bracket only the seven launch calls. Printing, the
// CPU reference, and the residuals stay in the caller.
template <typename Launch>
Tick time_seven(const std::array<m1_parity::SubCase, 7> &cases, Launch &launch,
                std::array<StoredLaunch, 7> &stored) {
  const auto earlier = std::chrono::steady_clock::now();
  stored[0].ok = launch(cases[0], stored[0].trace, stored[0].error,
                        sizeof stored[0].error);
  stored[1].ok = launch(cases[1], stored[1].trace, stored[1].error,
                        sizeof stored[1].error);
  stored[2].ok = launch(cases[2], stored[2].trace, stored[2].error,
                        sizeof stored[2].error);
  stored[3].ok = launch(cases[3], stored[3].trace, stored[3].error,
                        sizeof stored[3].error);
  stored[4].ok = launch(cases[4], stored[4].trace, stored[4].error,
                        sizeof stored[4].error);
  stored[5].ok = launch(cases[5], stored[5].trace, stored[5].error,
                        sizeof stored[5].error);
  stored[6].ok = launch(cases[6], stored[6].trace, stored[6].error,
                        sizeof stored[6].error);
  const auto later = std::chrono::steady_clock::now();
  return (later - earlier).count();
}

// One VAL-M1-001 sub-case block. Labels, widths, and bounds are that case.
inline int report_one(const m1_parity::SubCase &sc, const StoredLaunch &stored,
                      std::string &reported) {
  reported += sc.id;
  if (!stored.ok) {
    std::printf("sub-case %c (%s): FAIL: %s\n", sc.id, sc.name, stored.error);
    return 1;
  }

  const m1_parity::Reference expected = m1_parity::cpu_reference(sc);
  const sagitta::SphereTrace &got = stored.trace;
  const m1_parity::Status got_status = m1_parity::from_trace(got.status);
  int failures = 0;

  std::printf("sub-case %c (%s): reference %s, returned %s\n", sc.id, sc.name,
              m1_parity::to_string(expected.status),
              m1_parity::to_string(got_status));
  if (got_status != expected.status) {
    std::printf("  FAIL: status mismatch\n");
    ++failures;
  }

  const m1_parity::Promoted in = m1_parity::promoted_inputs(sc);
  bool ok = true;
  if (m1_parity::is_hit(expected.status) && m1_parity::is_hit(got_status)) {
    const m1_parity::Vec3 p = got.point;
    const m1_parity::Vec3 on_line{0.0 + got.t * in.direction.x,
                                  in.y0 + got.t * in.direction.y,
                                  in.z0 + got.t * in.direction.z};
    ok &= m1_parity::report("|t - t_ref| (mm)", std::abs(got.t - expected.t),
                            m1_parity::tol_position);
    ok &= m1_parity::report("max|P - P_ref| (mm)",
                            m1_parity::max_abs_diff(p, expected.point),
                            m1_parity::tol_position);
    ok &=
        m1_parity::report("max|n_hat - n_hat_ref|",
                          m1_parity::max_abs_diff(got.normal, expected.normal),
                          m1_parity::tol_direction);
    ok &= m1_parity::report(
        "|F(P)| (mm)",
        std::abs(in.c * (p.x * p.x + p.y * p.y + p.z * p.z) - 2.0 * p.z),
        m1_parity::tol_position);
    ok &= m1_parity::report(
        "|P - (P0 + t d)| (mm)",
        m1_parity::norm({p.x - on_line.x, p.y - on_line.y, p.z - on_line.z}),
        m1_parity::tol_line);
    ok &= m1_parity::report("|P_x| (mm)", std::abs(p.x), m1_parity::tol_exact);
  }
  if (expected.status == m1_parity::Status::refracted &&
      got_status == m1_parity::Status::refracted) {
    const m1_parity::Vec3 d_out = got.direction;
    ok &= m1_parity::report("max|d' - d'_ref|",
                            m1_parity::max_abs_diff(d_out, expected.direction),
                            m1_parity::tol_direction);
    ok &= m1_parity::report("abs(|d'| - 1)",
                            std::abs(m1_parity::norm(d_out) - 1.0),
                            m1_parity::tol_direction);
    ok &= m1_parity::report(
        "|n |d x n_hat| - n' |d' x n_hat||",
        std::abs(
            in.n * m1_parity::norm(m1_parity::cross(in.direction, got.normal)) -
            in.n_prime * m1_parity::norm(m1_parity::cross(d_out, got.normal))),
        m1_parity::tol_snell);
    ok &= m1_parity::report("|d'_x|", std::abs(d_out.x), m1_parity::tol_exact);
  }
  if (!ok) {
    ++failures;
  }
  return failures;
}

inline int report_stored(const std::array<m1_parity::SubCase, 7> &cases,
                         const std::array<StoredLaunch, 7> &stored) {
  int failures = 0;
  std::string reported;
  for (std::size_t i = 0; i < cases.size(); ++i) {
    failures += report_one(cases[i], stored[i], reported);
  }
  for (const char id : std::string_view{"ABCDEFG"}) {
    if (reported.find(id) == std::string::npos) {
      std::printf("FAIL: sub-case %c missing\n", id);
      ++failures;
    }
  }
  return failures;
}

inline bool order_is_abcdefg(const std::array<m1_parity::SubCase, 7> &cases) {
  constexpr char expected[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G'};
  for (std::size_t i = 0; i < cases.size(); ++i) {
    if (cases[i].id != expected[i]) {
      return false;
    }
  }
  return true;
}

inline int note_tick(Tick ticks) {
  if (!negative_tick(ticks)) {
    return 0;
  }
  std::printf("FAIL: tick count is negative\n");
  return 1;
}

// launch(sub-case, trace, error, error_capacity) is one existing kernel
// launch. It returns false on a launch failure.
template <typename Launch> int run(Launch launch) {
  const std::array<m1_parity::SubCase, 7> cases = m1_parity::make_sub_cases();
  print_clock();
  if (!order_is_abcdefg(cases)) {
    std::printf("FAIL: sub-case order is not ABCDEFG\n");
    return 1;
  }
  std::printf("workload launches_per_repetition %d warmup_repetitions %d "
              "timed_repetitions %d order ABCDEFG\n",
              launches_per_repetition, warmup_repetitions, timed_repetitions);

  int failures = 0;
  std::array<StoredLaunch, 7> stored{};
  stored = {};
  const Tick warmup_ticks = time_seven(cases, launch, stored);
  std::printf("warmup repetition 1 ticks ");
  print_tick(warmup_ticks);
  std::printf("\n");
  failures += note_tick(warmup_ticks);
  failures += report_stored(cases, stored);

  std::array<Tick, timed_repetitions> timed{};
  for (int repetition = 0; repetition < timed_repetitions; ++repetition) {
    stored = {};
    const Tick ticks = time_seven(cases, launch, stored);
    timed[static_cast<std::size_t>(repetition)] = ticks;
    std::printf("timed repetition %d ticks ", repetition + 1);
    print_tick(ticks);
    std::printf(" (tolerance to be set by measurement)\n");
    failures += note_tick(ticks);
    failures += report_stored(cases, stored);
  }

  std::array<Tick, timed_repetitions> ordered = timed;
  std::sort(ordered.begin(), ordered.end());
  const Tick minimum = ordered[0];
  const Tick median = ordered[1];
  const Tick maximum = ordered[2];
  std::array<Tick, timed_repetitions> sorted_again = timed;
  std::sort(sorted_again.begin(), sorted_again.end());
  if (minimum != sorted_again[0] || median != sorted_again[1] ||
      maximum != sorted_again[2]) {
    std::printf("FAIL: variance summary disagrees with the sorted samples\n");
    ++failures;
  }

  std::printf("variance samples %d minimum ", timed_repetitions);
  print_tick(minimum);
  std::printf(" median ");
  print_tick(median);
  std::printf(" maximum ");
  print_tick(maximum);
  std::printf(" (tolerance to be set by measurement)\n");
  return failures;
}

} // namespace l7_bench

#endif
