// VAL-L8-001 in docs/VALIDATION.md is the spec of this test.
// The viewer and the test each contain the pixel formula. The test's
// copy maps a fresh image_quality_meridional call. It does not call the
// viewer's mapping, and it does not read a mark to choose the index.

#include "sagitta/image_quality.hpp"
#include "sagitta_l8_spot_viewer_build_info.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <span>
#include <string>

namespace {

constexpr double kFieldDeg = 0.0;
constexpr double kPupilRadiusMm = 10.0;
constexpr double kPupilZMm = -10.0;
constexpr double kCurvature = 1.0 / 50.0;
constexpr double kN = 1.0;
constexpr double kNPrime = 1.5;
constexpr double kReferenceZMm = 10.0;
constexpr double kWavelengthUm = 0.5;
constexpr int kFrames = 2;
constexpr int kMaxSamples = 3;
constexpr const char *kTolerance = "(tolerance to be set by measurement)";

constexpr double kFrame1Py[] = {-1.0, 0.0, 1.0};
constexpr double kFrame2Py[] = {0.0};
const double *kFramePy[kFrames] = {kFrame1Py, kFrame2Py};
constexpr int kFrameCount[kFrames] = {3, 1};

static_assert(sizeof(kFrame1Py) / sizeof(kFrame1Py[0]) == 3);
static_assert(sizeof(kFrame2Py) / sizeof(kFrame2Py[0]) == 1);

const char *status_name(sagitta::ImageQualityStatus status) {
  switch (status) {
  case sagitta::ImageQualityStatus::evaluated:
    return "refracted";
  case sagitta::ImageQualityStatus::not_refracted:
    return "not_refracted";
  case sagitta::ImageQualityStatus::no_sphere_hit:
    return "no_sphere_hit";
  }
  return "unknown";
}

int count_text(const std::string &haystack, const char *needle) {
  int found = 0;
  const std::size_t length = std::char_traits<char>::length(needle);
  std::size_t pos = 0;
  while ((pos = haystack.find(needle, pos)) != std::string::npos) {
    ++found;
    pos += length;
  }
  return found;
}

bool evaluate_fan(std::span<const double> pupil,
                  std::span<sagitta::ImageSample> samples) {
  sagitta::ImageQualitySystem system{};
  const std::span<const double> frequencies;
  const std::span<const int> bins;
  const std::span<double> geo_mtf;
  const std::span<double> fft_mtf;
  return sagitta::image_quality_meridional(
      kFieldDeg, pupil, kPupilRadiusMm, kPupilZMm, kCurvature, kN, kNPrime,
      kReferenceZMm, kWavelengthUm, frequencies, bins, samples, geo_mtf,
      fft_mtf, system);
}

// The viewer's copy of the pixel formula.
struct SpotViewer {
  unsigned char image[32 * 32]{};

  static long pixel_x(double spot_x_mm) {
    return 16 + std::lround(spot_x_mm * 16.0);
  }

  static long pixel_y(double spot_y_mm) {
    return 16 - std::lround(spot_y_mm * 16.0);
  }

  void clear() {
    for (int i = 0; i < 32 * 32; ++i) {
      image[i] = 0;
    }
  }

  void mark(const sagitta::ImageSample *samples, int count) {
    for (int i = 0; i < count; ++i) {
      if (samples[i].status != sagitta::ImageQualityStatus::evaluated) {
        continue;
      }
      if (!std::isfinite(samples[i].spot_x_mm) ||
          !std::isfinite(samples[i].spot_y_mm)) {
        continue;
      }
      const long x = pixel_x(samples[i].spot_x_mm);
      const long y = pixel_y(samples[i].spot_y_mm);
      if (x < 0 || x > 31 || y < 0 || y > 31) {
        continue;
      }
      image[y * 32 + x] = 1;
    }
  }
};

// The test's copy of the pixel formula. Maps the fresh spot only.
struct FreshPixel {
  long x;
  long y;
};

FreshPixel map_fresh_spot(double spot_x_mm, double spot_y_mm) {
  FreshPixel pixel;
  pixel.x = 16 + std::lround(spot_x_mm * 16.0);
  pixel.y = 16 - std::lround(spot_y_mm * 16.0);
  return pixel;
}

struct Presented {
  double py;
  sagitta::ImageQualityStatus status;
  double spot_x;
  double spot_y;
  double fresh_x;
  double fresh_y;
  bool have_pixel;
  long pixel_x;
  long pixel_y;
  int mark;
};

struct FrameRecord {
  bool called;
  bool fresh_called;
  int pupil_count;
  double pupil[kMaxSamples];
  int marked_count;
  int sample_count;
  Presented samples[kMaxSamples];
  unsigned char image[32 * 32];
};

int count_marks(const unsigned char *image) {
  int marks = 0;
  for (int i = 0; i < 32 * 32; ++i) {
    if (image[i] == 1) {
      ++marks;
    }
  }
  return marks;
}

void prepare_pixels(FrameRecord &record) {
  for (int i = 0; i < record.sample_count; ++i) {
    Presented &sample = record.samples[i];
    sample.have_pixel =
        std::isfinite(sample.fresh_x) && std::isfinite(sample.fresh_y);
    sample.pixel_x = 0;
    sample.pixel_y = 0;
    sample.mark = -1;
    if (!sample.have_pixel) {
      continue;
    }
    const FreshPixel pixel = map_fresh_spot(sample.fresh_x, sample.fresh_y);
    sample.pixel_x = pixel.x;
    sample.pixel_y = pixel.y;
    if (pixel.x < 0 || pixel.x > 31 || pixel.y < 0 || pixel.y > 31) {
      continue;
    }
    sample.mark = record.image[pixel.y * 32 + pixel.x];
  }
}

} // namespace

int main() {
  int failures = 0;
  std::string output;
  char line[1024];
  int body_runs = 0;

  const auto emit = [&](const char *text) {
    std::fputs(text, stdout);
    output += text;
  };
  const auto emit_line = [&](const char *fmt, auto... args) {
    const int wrote = std::snprintf(line, sizeof(line), fmt, args...);
    if (wrote < 0 || static_cast<std::size_t>(wrote) >= sizeof(line)) {
      std::printf("FAIL: a required line was truncated\n");
      ++failures;
      return;
    }
    emit(line);
  };

  SpotViewer viewer;
  FrameRecord records[kFrames]{};

  const auto frame_body = [&](std::span<const double> pupil,
                              FrameRecord &record) {
    ++body_runs;
    record.pupil_count = static_cast<int>(pupil.size());
    record.called = false;
    record.sample_count = 0;
    viewer.clear();
    if (record.pupil_count < 0 || record.pupil_count > kMaxSamples) {
      return;
    }
    for (int i = 0; i < record.pupil_count; ++i) {
      record.pupil[i] = pupil[i];
    }
    sagitta::ImageSample samples[kMaxSamples]{};
    record.called = evaluate_fan(
        pupil, std::span<sagitta::ImageSample>(
                   samples, static_cast<std::size_t>(record.pupil_count)));
    if (record.called) {
      viewer.mark(samples, record.pupil_count);
      record.sample_count = record.pupil_count;
      for (int i = 0; i < record.pupil_count; ++i) {
        record.samples[i].py = pupil[i];
        record.samples[i].status = samples[i].status;
        record.samples[i].spot_x = samples[i].spot_x_mm;
        record.samples[i].spot_y = samples[i].spot_y_mm;
        record.samples[i].fresh_x = std::numeric_limits<double>::quiet_NaN();
        record.samples[i].fresh_y = std::numeric_limits<double>::quiet_NaN();
      }
    }
    for (int i = 0; i < 32 * 32; ++i) {
      record.image[i] = viewer.image[i];
    }
    record.marked_count = count_marks(record.image);
  };

  const auto fresh_call = [&](std::span<const double> pupil,
                              FrameRecord &record) {
    record.fresh_called = false;
    if (record.pupil_count < 0 || record.pupil_count > kMaxSamples ||
        record.sample_count != record.pupil_count) {
      return;
    }
    sagitta::ImageSample samples[kMaxSamples]{};
    record.fresh_called = evaluate_fan(
        pupil, std::span<sagitta::ImageSample>(
                   samples, static_cast<std::size_t>(record.pupil_count)));
    if (!record.fresh_called) {
      return;
    }
    for (int i = 0; i < record.sample_count; ++i) {
      record.samples[i].fresh_x = samples[i].spot_x_mm;
      record.samples[i].fresh_y = samples[i].spot_y_mm;
    }
  };

  for (int frame = 0; frame < kFrames; ++frame) {
    const std::span<const double> pupil(
        kFramePy[frame], static_cast<std::size_t>(kFrameCount[frame]));
    frame_body(pupil, records[frame]);
    fresh_call(pupil, records[frame]);
    prepare_pixels(records[frame]);
  }

  std::printf("VAL-L8-001 l8_spot_viewer\n");
  output += "VAL-L8-001 l8_spot_viewer\n";
  std::printf("compiler: %s %s\n", sagitta_build_info::compiler_id,
              sagitta_build_info::compiler_version);
  std::snprintf(line, sizeof(line), "compiler: %s %s\n",
                sagitta_build_info::compiler_id,
                sagitta_build_info::compiler_version);
  output += line;
  std::printf("build type: %s\n", sagitta_build_info::build_type);
  std::snprintf(line, sizeof(line), "build type: %s\n",
                sagitta_build_info::build_type);
  output += line;
  std::printf("compile commands: as recorded in compile_commands.json, "
              "without dependency-file options\n");
  output += "compile commands: as recorded in compile_commands.json, "
            "without dependency-file options\n";
  int compile_lines = 0;
  for (const auto &entry : sagitta_build_info::compile_commands) {
    std::printf("compile command (%s): %s\n", entry.source, entry.command);
    std::snprintf(line, sizeof(line), "compile command (%s): %s\n",
                  entry.source, entry.command);
    output += line;
    ++compile_lines;
  }

  emit_line("frames %d\n", body_runs);
  emit("image width 32 height 32 clear 0 mark 1 origin_x 16 "
       "origin_y 16 scale 16\n");
  emit_line("inputs field_deg %.17g pupil_radius_mm %.17g pupil_z_mm %.17g "
            "curvature %.17g n %.17g n_prime %.17g reference_z_mm %.17g "
            "wavelength_um %.17g\n",
            kFieldDeg, kPupilRadiusMm, kPupilZMm, kCurvature, kN, kNPrime,
            kReferenceZMm, kWavelengthUm);

  for (int frame = 0; frame < kFrames; ++frame) {
    const FrameRecord &record = records[frame];
    char pupils[128];
    pupils[0] = '\0';
    std::size_t used = 0;
    for (int i = 0; i < record.pupil_count; ++i) {
      const int wrote =
          std::snprintf(pupils + used, sizeof(pupils) - used, "%s%.17g",
                        i == 0 ? "" : " ", record.pupil[i]);
      if (wrote < 0 ||
          static_cast<std::size_t>(wrote) >= sizeof(pupils) - used) {
        std::printf("FAIL: a required line was truncated\n");
        ++failures;
        break;
      }
      used += static_cast<std::size_t>(wrote);
    }
    emit_line("frame %d pupil_count %d Py %s marked_count %d\n", frame + 1,
              record.pupil_count, pupils, record.marked_count);
    for (int i = 0; i < record.sample_count; ++i) {
      const Presented &sample = record.samples[i];
      emit_line("frame %d sample Py %.17g status %s spot_x %.17g "
                "spot_y %.17g spot_x_fresh %.17g spot_y_fresh %.17g "
                "pixel_x %ld pixel_y %ld mark %d\n",
                frame + 1, sample.py, status_name(sample.status), sample.spot_x,
                sample.spot_y, sample.fresh_x, sample.fresh_y, sample.pixel_x,
                sample.pixel_y, sample.mark);
      const double spot_x_diff = std::abs(sample.spot_x - sample.fresh_x);
      const double spot_y_diff = std::abs(sample.spot_y - sample.fresh_y);
      emit_line("frame %d |spot_x - spot_x_fresh| %.17g %s\n", frame + 1,
                spot_x_diff, kTolerance);
      emit_line("frame %d |spot_y - spot_y_fresh| %.17g %s\n", frame + 1,
                spot_y_diff, kTolerance);
    }
  }

  const FrameRecord &frame1 = records[0];
  const FrameRecord &frame2 = records[1];
  int marginal_lines = 0;
  for (int i = 0; i < frame1.sample_count; ++i) {
    const Presented &sample = frame1.samples[i];
    if (!sample.have_pixel) {
      continue;
    }
    bool same_as_frame2 = false;
    if (frame2.sample_count == 1 && frame2.samples[0].have_pixel &&
        sample.pixel_x == frame2.samples[0].pixel_x &&
        sample.pixel_y == frame2.samples[0].pixel_y) {
      same_as_frame2 = true;
    }
    if (same_as_frame2) {
      continue;
    }
    if (sample.pixel_x < 0 || sample.pixel_x > 31 || sample.pixel_y < 0 ||
        sample.pixel_y > 31) {
      continue;
    }
    const int mark = frame2.image[sample.pixel_y * 32 + sample.pixel_x];
    emit_line("frame 2 marginal pixel_x %ld pixel_y %ld mark %d\n",
              sample.pixel_x, sample.pixel_y, mark);
    ++marginal_lines;
  }

  if (output.find("VAL-L8-001 l8_spot_viewer\n") == std::string::npos) {
    std::printf("FAIL: missing header\n");
    ++failures;
  }
  if (output.find("compiler: ") == std::string::npos) {
    std::printf("FAIL: missing compiler line\n");
    ++failures;
  }
  if (output.find("build type: ") == std::string::npos) {
    std::printf("FAIL: missing build type\n");
    ++failures;
  }
  if (compile_lines == 0 ||
      output.find("compile command (") == std::string::npos) {
    std::printf("FAIL: missing compile command\n");
    ++failures;
  }
  if (output.find("frames 2\n") == std::string::npos) {
    std::printf("FAIL: missing frames line\n");
    ++failures;
  }
  if (output.find("image width 32 height 32 clear 0 mark 1 origin_x 16 "
                  "origin_y 16 scale 16\n") == std::string::npos) {
    std::printf("FAIL: missing image line\n");
    ++failures;
  }
  if (count_text(output, "inputs field_deg ") != 1) {
    std::printf("FAIL: missing inputs line\n");
    ++failures;
  }
  if (output.find("frame 1 pupil_count 3 Py -1 0 1 marked_count 3\n") ==
      std::string::npos) {
    std::printf("FAIL: missing frame 1 pupil line\n");
    ++failures;
  }
  if (count_text(output, "frame 1 sample Py ") != 3) {
    std::printf("FAIL: missing frame 1 sample line\n");
    ++failures;
  }
  if (count_text(output, "frame 1 |spot_x - spot_x_fresh| ") != 3 ||
      count_text(output, "frame 1 |spot_y - spot_y_fresh| ") != 3) {
    std::printf("FAIL: missing frame 1 difference line\n");
    ++failures;
  }
  if (output.find("frame 2 pupil_count 1 Py 0 marked_count 1\n") ==
      std::string::npos) {
    std::printf("FAIL: missing frame 2 pupil line\n");
    ++failures;
  }
  if (count_text(output, "frame 2 sample Py ") != 1) {
    std::printf("FAIL: missing frame 2 sample line\n");
    ++failures;
  }
  if (count_text(output, "frame 2 |spot_x - spot_x_fresh| ") != 1 ||
      count_text(output, "frame 2 |spot_y - spot_y_fresh| ") != 1) {
    std::printf("FAIL: missing frame 2 difference line\n");
    ++failures;
  }
  if (count_text(output, "frame 2 marginal pixel_x ") != marginal_lines ||
      count_text(output, " mark 0\n") != marginal_lines) {
    std::printf("FAIL: missing frame 2 marginal line\n");
    ++failures;
  }
  if (count_text(output, " mark 1\n") != 4) {
    std::printf("FAIL: missing mark on a sample line\n");
    ++failures;
  }

  if (body_runs != 2) {
    std::printf("FAIL: the frame body ran %d time(s)\n", body_runs);
    ++failures;
  }
  for (int frame = 0; frame < kFrames; ++frame) {
    const FrameRecord &record = records[frame];
    if (!record.called || !record.fresh_called) {
      std::printf("FAIL: image_quality_meridional returned false\n");
      ++failures;
    }
    for (int i = 0; i < record.sample_count; ++i) {
      const Presented &sample = record.samples[i];
      if (sample.status != sagitta::ImageQualityStatus::evaluated) {
        std::printf("FAIL: sample status is %s\n", status_name(sample.status));
        ++failures;
      }
      const double spot_x_diff = std::abs(sample.spot_x - sample.fresh_x);
      const double spot_y_diff = std::abs(sample.spot_y - sample.fresh_y);
      const double values[] = {sample.spot_x,  sample.spot_y, sample.fresh_x,
                               sample.fresh_y, spot_x_diff,   spot_y_diff};
      for (double value : values) {
        if (!std::isfinite(value)) {
          std::printf("FAIL: a spot or a difference is not finite\n");
          ++failures;
          break;
        }
      }
      if (!sample.have_pixel) {
        continue;
      }
      if (sample.pixel_x < 0 || sample.pixel_x > 31 || sample.pixel_y < 0 ||
          sample.pixel_y > 31) {
        std::printf("FAIL: an expected pixel is outside 0 .. 31\n");
        ++failures;
      } else if (sample.mark != 1) {
        std::printf("FAIL: the expected pixel is not marked\n");
        ++failures;
      }
      for (int j = i + 1; j < record.sample_count; ++j) {
        const Presented &other = record.samples[j];
        if (!other.have_pixel) {
          continue;
        }
        if (sample.pixel_x == other.pixel_x &&
            sample.pixel_y == other.pixel_y) {
          std::printf("FAIL: two expected pixels share an index\n");
          ++failures;
        }
      }
    }
  }
  if (frame1.marked_count != 3 || frame2.marked_count != 1) {
    std::printf("FAIL: marked_count is %d then %d\n", frame1.marked_count,
                frame2.marked_count);
    ++failures;
  }
  for (int i = 0; i < frame1.sample_count; ++i) {
    const Presented &sample = frame1.samples[i];
    if (!sample.have_pixel) {
      continue;
    }
    bool same_as_frame2 = false;
    if (frame2.sample_count == 1 && frame2.samples[0].have_pixel &&
        sample.pixel_x == frame2.samples[0].pixel_x &&
        sample.pixel_y == frame2.samples[0].pixel_y) {
      same_as_frame2 = true;
    }
    if (same_as_frame2) {
      continue;
    }
    if (sample.pixel_x < 0 || sample.pixel_x > 31 || sample.pixel_y < 0 ||
        sample.pixel_y > 31) {
      continue;
    }
    const int mark = frame2.image[sample.pixel_y * 32 + sample.pixel_x];
    if (mark != 0) {
      std::printf("FAIL: a frame 1 marginal pixel is still marked\n");
      ++failures;
    }
  }

  std::printf("result: %s, %d failure(s)\n", failures == 0 ? "pass" : "FAIL",
              failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
