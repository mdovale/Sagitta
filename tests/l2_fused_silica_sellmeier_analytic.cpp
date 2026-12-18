// VAL-L2-001 in docs/VALIDATION.md is the spec of this test. n_formula is
// this file's own evaluation of formula 1. It does not call
// fused_silica_malitson.

#include "sagitta/dispersion.hpp"
#include "sagitta_l2_fused_silica_build_info.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>

namespace {

// The test's own fp64 expression of formula 1. Same decimals as the
// library, written here so the expected index is not a library call.
double n_formula(double lambda) {
  const double c1 = 0.0;
  const double c2 = 0.6961663;
  const double c3 = 0.0684043;
  const double c4 = 0.4079426;
  const double c5 = 0.1162414;
  const double c6 = 0.8974794;
  const double c7 = 9.896161;
  const double l2 = lambda * lambda;
  const double n2 = 1.0 + c1 + (c2 * l2) / (l2 - (c3 * c3)) +
                    (c4 * l2) / (l2 - (c5 * c5)) + (c6 * l2) / (l2 - (c7 * c7));
  return std::sqrt(n2);
}

const char *status_name(sagitta::DispersionStatus status) {
  switch (status) {
  case sagitta::DispersionStatus::evaluated:
    return "evaluated";
  case sagitta::DispersionStatus::out_of_range:
    return "out_of_range";
  }
  return "unknown";
}

struct Input {
  const char *label;
  double wavelength;
  bool in_range;
};

} // namespace

int main() {
  int failures = 0;
  std::string output;
  const auto emit = [&](const char *line) {
    std::fputs(line, stdout);
    output += line;
  };

  std::printf("VAL-L2-001 l2_fused_silica_sellmeier_analytic\n");
  std::printf("compiler: %s %s\n", sagitta_build_info::compiler_id,
              sagitta_build_info::compiler_version);
  std::printf("build type: %s\n", sagitta_build_info::build_type);
  std::printf("compile commands: as recorded in compile_commands.json, "
              "without dependency-file options\n");
  for (const auto &entry : sagitta_build_info::compile_commands) {
    std::printf("compile command (%s): %s\n", entry.source, entry.command);
  }

  const double quiet_nan = std::numeric_limits<double>::quiet_NaN();
  const Input inputs[] = {
      {"0.21", 0.21, true}, {"1", 1.0, true},    {"6.7", 6.7, true},
      {"0.2", 0.2, false},  {"6.8", 6.8, false}, {"nan", quiet_nan, false},
  };

  for (const Input &input : inputs) {
    const sagitta::Dispersion result =
        sagitta::fused_silica_malitson(input.wavelength);
    const char *status = status_name(result.status);
    const sagitta::DispersionStatus expected_status =
        input.in_range ? sagitta::DispersionStatus::evaluated
                       : sagitta::DispersionStatus::out_of_range;
    char line[768];

    if (input.in_range) {
      const double formula = n_formula(input.wavelength);
      const double diff = std::fabs(result.n - formula);
      std::snprintf(
          line, sizeof(line),
          "wavelength %s status %s n %.17g n_formula %.17g "
          "|n - n_formula| %.17g (tolerance to be set by measurement)\n",
          input.label, status, result.n, formula, diff);
      emit(line);
      if (result.status != expected_status) {
        std::printf("FAIL: %s status is %s\n", input.label, status);
        ++failures;
      }
      if (!std::isfinite(result.n)) {
        std::printf("FAIL: %s n is not finite\n", input.label);
        ++failures;
      }
      if (!(result.n > 0.0)) {
        std::printf("FAIL: %s n is not greater than 0\n", input.label);
        ++failures;
      }
      if (!std::isfinite(diff)) {
        std::printf("FAIL: %s |n - n_formula| is not finite\n", input.label);
        ++failures;
      }
    } else {
      if (std::isnan(result.n)) {
        std::snprintf(line, sizeof(line), "wavelength %s status %s n nan\n",
                      input.label, status);
      } else {
        std::snprintf(line, sizeof(line), "wavelength %s status %s n %.17g\n",
                      input.label, status, result.n);
      }
      emit(line);
      if (result.status != expected_status) {
        std::printf("FAIL: %s status is %s\n", input.label, status);
        ++failures;
      }
      if (!std::isnan(result.n)) {
        std::printf("FAIL: %s n is not nan\n", input.label);
        ++failures;
      }
    }
  }

  const char *required[] = {
      "wavelength 0.21 status", "wavelength 1 status",
      "wavelength 6.7 status",  "wavelength 0.2 status",
      "wavelength 6.8 status",  "wavelength nan status",
  };
  for (const char *token : required) {
    if (output.find(token) == std::string::npos) {
      std::printf("FAIL: missing input %s\n", token);
      ++failures;
    }
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
