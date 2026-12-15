#include "sagitta/trace_sphere_metal.hpp"

#include "host_error.hpp"
#include "trace_sphere_gpu.hpp"

#include <cstddef>
#include <cstring>
#include <limits>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

namespace sagitta {
namespace {

constexpr std::size_t in_size = 9 * sizeof(float);
constexpr std::size_t out_size = sizeof(int) + 10 * sizeof(float);

static_assert(sizeof(sagitta_trace_sphere_in) == in_size);
static_assert(sizeof(sagitta_trace_sphere_out) == out_size);
static_assert(static_cast<int>(TraceStatus::refracted) ==
              SAGITTA_TRACE_REFRACTED);
static_assert(static_cast<int>(TraceStatus::total_internal_reflection) ==
              SAGITTA_TRACE_TIR);
static_assert(static_cast<int>(TraceStatus::miss) == SAGITTA_TRACE_MISS);

SphereTrace nan_trace() noexcept {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const Vec3 nan3{nan, nan, nan};
  return {TraceStatus::miss, nan, nan3, nan3, nan3};
}

void copy_ns(char *error, std::size_t capacity, NSString *text,
             const char *fallback) noexcept {
  const char *utf = fallback;
  if (text != nil) {
    const char *converted = text.UTF8String;
    if (converted != nullptr) {
      utf = converted;
    }
  }
  detail::copy_error(error, capacity, utf);
}

bool fill_trace(const sagitta_trace_sphere_out &out, SphereTrace &trace,
                char *error, std::size_t error_capacity) noexcept {
  TraceStatus status = TraceStatus::miss;
  switch (out.status) {
  case SAGITTA_TRACE_REFRACTED:
    status = TraceStatus::refracted;
    break;
  case SAGITTA_TRACE_TIR:
    status = TraceStatus::total_internal_reflection;
    break;
  case SAGITTA_TRACE_MISS:
    status = TraceStatus::miss;
    break;
  default:
    detail::copy_error(error, error_capacity,
                       "metal status is not refracted, TIR, or miss");
    return false;
  }

  trace.status = status;
  trace.t = static_cast<double>(out.t);
  trace.point = {static_cast<double>(out.point_x),
                 static_cast<double>(out.point_y),
                 static_cast<double>(out.point_z)};
  trace.normal = {static_cast<double>(out.normal_x),
                  static_cast<double>(out.normal_y),
                  static_cast<double>(out.normal_z)};
  trace.direction = {static_cast<double>(out.direction_x),
                     static_cast<double>(out.direction_y),
                     static_cast<double>(out.direction_z)};
  if (status == TraceStatus::miss) {
    trace = nan_trace();
  } else if (status == TraceStatus::total_internal_reflection) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    trace.direction = {nan, nan, nan};
  }
  detail::copy_error(error, error_capacity, "");
  return true;
}

} // namespace

bool metal_device_name(char *destination, std::size_t destination_capacity,
                       char *error, std::size_t error_capacity) noexcept {
  if (destination != nullptr && destination_capacity > 0) {
    destination[0] = '\0';
  }
  @autoreleasepool {
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    if (device == nil) {
      detail::copy_error(error, error_capacity, "no default Metal device");
      return false;
    }
    copy_ns(destination, destination_capacity, device.name, "");
    detail::copy_error(error, error_capacity, "");
    return destination == nullptr || destination_capacity == 0 ||
           destination[0] != '\0';
  }
}

bool trace_sphere_metal(double curvature, Vec3 origin, Vec3 direction, double n,
                        double n_prime, SphereTrace &trace, char *error,
                        std::size_t error_capacity) noexcept {
  trace = nan_trace();
#ifndef SAGITTA_TRACE_SPHERE_METALLIB
  detail::copy_error(error, error_capacity,
                     "metal library path was not compiled in");
  return false;
#else
  sagitta_trace_sphere_in input{};
  input.curvature = round_to_fp32(curvature);
  input.origin_x = round_to_fp32(origin.x);
  input.origin_y = round_to_fp32(origin.y);
  input.origin_z = round_to_fp32(origin.z);
  input.direction_x = round_to_fp32(direction.x);
  input.direction_y = round_to_fp32(direction.y);
  input.direction_z = round_to_fp32(direction.z);
  input.n = round_to_fp32(n);
  input.n_prime = round_to_fp32(n_prime);

  @autoreleasepool {
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    if (device == nil) {
      detail::copy_error(error, error_capacity, "no default Metal device");
      return false;
    }

    NSString *path =
        [NSString stringWithUTF8String:SAGITTA_TRACE_SPHERE_METALLIB];
    NSURL *url = [NSURL fileURLWithPath:path];
    NSError *library_error = nil;
    id<MTLLibrary> library =
        [device newLibraryWithURL:url error:&library_error];
    if (library == nil) {
      copy_ns(error, error_capacity, library_error.localizedDescription,
              "metal library failed to load");
      return false;
    }

    id<MTLFunction> function = [library newFunctionWithName:@"trace_sphere"];
    if (function == nil) {
      detail::copy_error(error, error_capacity,
                         "metal function trace_sphere is not in the library");
      return false;
    }

    NSError *pipeline_error = nil;
    id<MTLComputePipelineState> pipeline =
        [device newComputePipelineStateWithFunction:function
                                              error:&pipeline_error];
    if (pipeline == nil) {
      copy_ns(error, error_capacity, pipeline_error.localizedDescription,
              "metal pipeline failed to build");
      return false;
    }

    id<MTLBuffer> in_buffer =
        [device newBufferWithBytes:&input
                            length:sizeof(input)
                           options:MTLResourceStorageModeShared];
    id<MTLBuffer> out_buffer =
        [device newBufferWithLength:sizeof(sagitta_trace_sphere_out)
                            options:MTLResourceStorageModeShared];
    if (in_buffer == nil || out_buffer == nil) {
      detail::copy_error(error, error_capacity,
                         "metal buffer allocation failed");
      return false;
    }
    std::memset(out_buffer.contents, 0, sizeof(sagitta_trace_sphere_out));

    id<MTLCommandQueue> queue = [device newCommandQueue];
    id<MTLCommandBuffer> command = [queue commandBuffer];
    id<MTLComputeCommandEncoder> encoder = [command computeCommandEncoder];
    if (queue == nil || command == nil || encoder == nil) {
      detail::copy_error(error, error_capacity,
                         "metal command objects failed to build");
      return false;
    }
    [encoder setComputePipelineState:pipeline];
    [encoder setBuffer:in_buffer offset:0 atIndex:0];
    [encoder setBuffer:out_buffer offset:0 atIndex:1];
    [encoder dispatchThreads:MTLSizeMake(1, 1, 1)
        threadsPerThreadgroup:MTLSizeMake(1, 1, 1)];
    [encoder endEncoding];
    [command commit];
    [command waitUntilCompleted];
    if (command.status != MTLCommandBufferStatusCompleted) {
      copy_ns(error, error_capacity, command.error.localizedDescription,
              "metal command buffer did not complete");
      return false;
    }

    const auto *out =
        static_cast<const sagitta_trace_sphere_out *>(out_buffer.contents);
    return fill_trace(*out, trace, error, error_capacity);
  }
#endif
}

} // namespace sagitta
