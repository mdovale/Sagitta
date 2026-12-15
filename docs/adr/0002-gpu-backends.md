# ADR-0002: GPU backends in the build

- Status: Accepted (tests: `m1_sphere_snell_parity_metal`, `m1_sphere_snell_parity_cuda`).
- Date: 2026-12-12
- Roadmap item: [M1](../ROADMAP.md#m1)

## Context

M1 cannot add the VAL-M0-001 trace on Metal and CUDA without deciding how those backends enter the CMake build and where their host entry points sit. [ADR-0001](0001-language-and-build.md) left every GPU API undecided, on the assumption that both kernel languages are C++ dialects. That assumption holds: Metal is a C++17-based language in Metal 4 (C++14 before that), and CUDA device code is C++ compiled by nvcc. Metal does not provide the C++ standard library, so the kernels share a plain data struct and not `<cmath>`.

The CPU fp64 library is the reference. It is not changed so that a backend matches it. Apple's Metal language has no `double` type, and the GeForce RTX 4090's fp64 rate is 1/64 of its fp32 rate, so the kernels compute in fp32. No third-party library is added. metal-cpp, and any other C++ wrapper around Metal, is rejected.

## Decision

1. `sagitta_core` stays the CPU fp64 reference. `intersect_sphere` and `refract` are unchanged and do not include a GPU header.
2. The M1 host surface is `sagitta::SphereTrace` and `sagitta::round_to_fp32` in `include/sagitta/sphere_trace.hpp`, plus one launch function per backend: `sagitta::trace_sphere_metal` and `sagitta::trace_sphere_cuda`. Each launch takes the reference's scalar inputs and writes a `SphereTrace` whose fp64 fields hold the fp32 results, promoted exactly. There is no virtual backend, no plugin, and no batch of rays.
3. Each backend is its own static library, `sagitta_metal` or `sagitta_cuda`, linked only into its parity test. `SAGITTA_ENABLE_METAL` and `SAGITTA_ENABLE_CUDA` default to ON. A missing toolchain leaves that backend out of the build and does not fail the configure. The CPU test still builds.
4. Metal host code is Objective-C++ and links the SDK frameworks Metal and Foundation. The shader is compiled offline with `xcrun -sdk macosx metal -c`, then packed with `xcrun -sdk macosx metallib`. The metallib path is compiled into the host object. CUDA uses CMake's CUDA language (`enable_language`, available since CMake 3.8) and the installed toolkit. No wrapper library is vendored.
5. When the user has not set `CMAKE_CUDA_ARCHITECTURES`, it defaults to `native` (CMake 3.24). Enabling CUDA on an older CMake is a configure error. The CPU minimum stays 3.20.4, from ADR-0001.
6. Warning flags stay on C++ and Objective-C++. They are not passed through to `nvcc` or `metal`.

Not decided here: tolerances, which quantities remain fp32 after the measurement, a dispatcher that hides the backend name, batches of rays, and gradients.

## Evaluation criteria

- **No new dependency.** The platform SDKs are the compilers and frameworks already required to run the backend. A vendored wrapper would be a dependency, and it was rejected.
- **The reference stays the reference.** GPU types and GPU languages do not enter `sagitta_core`. A machine without that SDK still configures and runs `m0_sphere_snell_analytic`.
- **One trace, one launch.** M1 traces one ray. A virtual interface or a batch API would design a later milestone.
- **The kernel languages really are C++ dialects.** Host C++ and the kernels share the input and output struct. They do not share the C++ standard library, because Metal forbids it.

## Consequences

- The parity tests are the callers. A program that wants a backend names `trace_sphere_metal` or `trace_sphere_cuda`.
- The Metal test loads a metallib from an absolute build-tree path. It runs from the build that compiled it.
- CUDA code generation follows the GPUs present at configure time, unless `CMAKE_CUDA_ARCHITECTURES` is set.
- Revisit this ADR if a backend cannot be built without a third-party wrapper, or if the host surface needs a dispatcher that hides the backend name.
- **Acceptance:** met by `m1_sphere_snell_parity_metal` and `m1_sphere_snell_parity_cuda`. Each test exercises the build and the launch function for its backend.

## Evidence

All accessed 2026-12-12. Provenance: PROV-0004 through PROV-0009 in [CLEAN_ROOM.md](../CLEAN_ROOM.md#provenance-log).

- Metal is C++-based, and it has no `double` type: Metal Shading Language Specification 4.1, sections 1.5 and 2.1, https://developer.apple.com/metal/Metal-Shading-Language-Specification.pdf
- M5-series is Apple GPU family Apple10: Metal Feature Set Tables (document date 2026-10-23), https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf
- AD102 fp64 rate is 1/64 of fp32: https://images.nvidia.com/aem-dam/Solutions/geforce/ada/nvidia-ada-gpu-architecture.pdf
- CUDA device code is C++: https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/intro-to-cuda-cpp.html and https://docs.nvidia.com/cuda/cuda-programming-guide/05-appendices/cpp-language-support.html
- CMake CUDA (3.8), OBJCXX (3.16), `CheckLanguage`, and `native` architectures (3.24): https://cmake.org/cmake/help/latest/command/enable_language.html , https://cmake.org/cmake/help/latest/module/CheckLanguage.html , https://cmake.org/cmake/help/latest/prop_tgt/CUDA_ARCHITECTURES.html
- Offline `metal` then `metallib`: https://developer.apple.com/library/archive/documentation/Miscellaneous/Conceptual/MetalProgrammingGuide/Dev-Technique/Dev-Technique.html
