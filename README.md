# Sagitta

Goal: a differentiable, GPU-native optical simulation engine and lens optimizer, with hand-written Metal and CUDA backends behind one abstraction, checked against a CPU fp64 reference.

## Status

M0, M1, L1, L2, L3, L4, L5, L6, L7 and L8 exit criteria are met. L1 is a meridional fan through two spherical surfaces, on the CPU reference and in fp32. L2 is a CPU fp64 dispersion model for fused silica. L3 is a CPU fp64 partial derivative of intersection distance with respect to curvature on one ray. L4 is a CPU fp64 spot diagram, wavefront, geometric MTF, and FFT MTF for one meridional fan through one spherical surface. L5 traces one published plano-convex lens, object at infinity, on axis, with the existing two-surface function. L6 searches one curvature of that lens with a CPU fp64 bracket search. Those tests print their error. The L1 measurements are recorded and the tolerances are set (see [Results](#results)). The L2, L3, L4, L5, and L6 regression bounds are to be set by measurement. L7 times the existing single-ray `trace_sphere` kernel on Metal and on CUDA. The L7 report is the [VAL-L7-001](artifacts/VAL-L7-001/2026-12-18_65a8408/README.md) artifact. L8 draws the current spots from `image_quality_meridional` into an offscreen image. The test opens no window. The L8 spot-difference bounds are to be set by measurement. This page states no speed number.

## Why

Ray tracing contains steps that lose precision through cancellation, and the GPU backends are expected to compute at least some quantities in fp32. This project builds an optical engine in which each GPU result is compared against a CPU fp64 reference and the error is published, one validated step at a time.

## Operating principles

These principles are part of the project's constitution and change only with the maintainer.

1. **Verifiable correctness.** Every claim about correctness, gradients or speed maps to a named test or benchmark. Validation cases are specified in [docs/VALIDATION.md](docs/VALIDATION.md) before results exist.
2. **Honest benchmarks.** No performance claim without a benchmark artifact: hardware, commit hash, command and raw output ([docs/BENCHMARKING.md](docs/BENCHMARKING.md)).
3. **Precision is measured.** GPU precision choices start `unset` and are set by measurement against the CPU fp64 reference. Errors are reported, not tuned away ([docs/NUMERICS.md](docs/NUMERICS.md)).
4. **Clean architecture.** One written kernel spec, two hand-written implementations (Metal and CUDA), and a parity test per kernel. No machine-learning framework in the runtime ([docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)).
5. **Reproducibility.** Every result is tied to a commit, a command and a machine.
6. **Clean room.** Only published physics, public patents, openly licensed material and original work ([docs/CLEAN_ROOM.md](docs/CLEAN_ROOM.md)).

## Non-goals

- An OpticStudio clone.
- CAD import or export.
- Tolerancing workflows.
- Stray-light or coating analysis.
- GUI-heavy workflows.

## Quickstart

Requires CMake 3.20.4 or newer and a C++20 compiler. Checked on macOS with Apple clang 21 and GCC 14, and on Windows 11 with MSVC 19.52 and nvcc 13.5. Linux is not checked yet.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The test output starts with the compiler, the build type, and each compile command as recorded in `compile_commands.json`. Generators that do not write that file, such as Visual Studio and Xcode, print the commands as unavailable.

On Apple, the configure also builds `m1_sphere_snell_parity_metal` when `xcrun metal` is found. `SAGITTA_ENABLE_METAL=OFF` skips it. On a machine with `nvcc`, the configure also builds `m1_sphere_snell_parity_cuda`. `SAGITTA_ENABLE_CUDA=OFF` skips it.

## Results

| Check | Error vs reference | Tolerance | Hardware | Commit |
|---|---|---|---|---|
| M0 analytic test, `m0_sphere_snell_analytic` ([VAL-M0-001](docs/VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index)) | All 7 statuses match. Max error 3.553e-15 mm in t and P, 1.110e-16 in n̂ and d′. Both compilers print identical results ([artifact](artifacts/VAL-M0-001/2026-12-11_523b8c2/README.md)) | 8·u·S per quantity (5.684e-14 mm for lengths), 0 for P_x and d′_x | Apple M5 Ultra, macOS 27.2.1, Apple clang 21.0.0 and GCC 14.4.0 | `523b8c2` |
| M1 parity check, `m1_sphere_snell_parity_metal` and `m1_sphere_snell_parity_cuda` ([VAL-M1-001](docs/VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001)) | All 7 statuses match. Largest \|t − t_ref\| and max\|P − P_ref\| are 3.815e-6 mm (sub-case E). \|P_x\| and \|d′_x\| are 0 ([artifact](artifacts/VAL-M1-001/2026-12-12_47a4f99/README.md)) | 8e-6 mm for t, P and F(P); 8e-7 mm for the line residual; 2e-7 for n̂, d′ and \|d′\|−1; 8e-8 for the Snell residual; 0 for P_x and d′_x | Apple M5 Ultra, macOS 27.2.1, metal 32023.922; RTX 4090, Windows 11 Pro, nvcc 13.5.37 | `47a4f99` |
| L1 fan, `l1_meridional_fan_analytic` ([VAL-L1-001](docs/VALIDATION.md#val-l1-001-meridional-fan-through-one-surface)) | All 4 statuses match. Largest \|t − t_exp\| is 3.553e-15 mm (sample C). Apple clang and GCC agree on the result lines; MSVC differs on 6 lines ([artifact](artifacts/VAL-L1-001/2026-12-12_213e1d0/README.md)) | 5.684e-14 mm for lengths; 8.882e-16 for directions; 1.776e-15 for the Snell residual; 0 for exact zeros | Apple M5 Ultra, macOS 27.2.1, Apple clang 21.0.0 and GCC 14.4.0; Windows 11 Pro, MSVC 19.52.37029.0 | `213e1d0` |
| L1 fan parity, `l1_meridional_fan_parity_metal` and `l1_meridional_fan_parity_cuda` ([VAL-L1-002](docs/VALIDATION.md#val-l1-002-fan-parity-for-val-l1-001)) | All 4 statuses match. Largest \|F(P)\| is 1.580e-6 mm (sample B), both backends ([artifact](artifacts/VAL-L1-002/2026-12-12_213e1d0/README.md)) | 4e-6 mm for t, P and F(P); 1e-6 mm for the line residual; 4e-7 for n̂, d′ and \|d′\|−1; 8e-8 for the Snell residual; 0 for P_x and d′_x | Apple M5 Ultra, macOS 27.2.1, metal 32023.922; RTX 4090, Windows 11 Pro, nvcc 13.5.37 | `213e1d0` |
| L1 two-surface ray, `l1_two_surface_ray_analytic` ([VAL-L1-003](docs/VALIDATION.md#val-l1-003-one-ray-through-two-surfaces)) | All 3 statuses match. Largest \|F(P)\| is 1.695e-15 mm on the plane (Apple clang and GCC). MSVC's largest length error is 1.332e-15 mm ([artifact](artifacts/VAL-L1-003/2026-12-12_213e1d0/README.md)) | 5.684e-14 mm for lengths; 8.882e-16 for directions; 1.776e-15 for the Snell residual; 0 for exact zeros | Apple M5 Ultra, macOS 27.2.1, Apple clang 21.0.0 and GCC 14.4.0; Windows 11 Pro, MSVC 19.52.37029.0 | `213e1d0` |
| L1 two-surface fan, `l1_two_surface_fan_analytic` ([VAL-L1-004](docs/VALIDATION.md#val-l1-004-meridional-fan-through-two-surfaces)) | All 4 statuses match. Largest s1 \|t − t_exp\| is 3.553e-15 mm (sample C), all three compilers ([artifact](artifacts/VAL-L1-004/2026-12-12_213e1d0/README.md)) | 5.684e-14 mm for lengths; 8.882e-16 for directions; 1.776e-15 for the Snell residual; 0 for exact zeros | Apple M5 Ultra, macOS 27.2.1, Apple clang 21.0.0 and GCC 14.4.0; Windows 11 Pro, MSVC 19.52.37029.0 | `213e1d0` |
| L1 two-surface fan parity, `l1_two_surface_fan_parity_metal` and `l1_two_surface_fan_parity_cuda` ([VAL-L1-005](docs/VALIDATION.md#val-l1-005-fan-parity-for-val-l1-004)) | All 4 statuses match. Largest s1 \|F(P)\| is 1.580e-6 mm (sample B), both backends. On the plane, 6.577e-7 mm ([artifact](artifacts/VAL-L1-005/2026-12-12_213e1d0/README.md)) | 4e-6 mm for t, P and F(P); 1e-6 mm for the line residual; 4e-7 for n̂, d′ and \|d′\|−1; 8e-8 for the Snell residual; 0 for P_x and d′_x | Apple M5 Ultra, macOS 27.2.1, metal 32023.922; RTX 4090, Windows 11 Pro, nvcc 13.5.37 | `213e1d0` |

## Documentation

- [docs/ROADMAP.md](docs/ROADMAP.md): milestones and exit criteria.
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): invariants, what stands through L7, the L8 viewer, and their risks.
- [docs/NUMERICS.md](docs/NUMERICS.md): units, coordinates, sign conventions, and precision policy.
- [docs/VALIDATION.md](docs/VALIDATION.md): test specifications.
- [docs/BENCHMARKING.md](docs/BENCHMARKING.md): the rule for performance claims.
- [docs/CLEAN_ROOM.md](docs/CLEAN_ROOM.md): source policy and provenance log.
- [docs/kernels/](docs/kernels/TEMPLATE.md): kernel specs, one per kernel, starting with M1.
- [docs/adr/](docs/adr/0000-template.md): architecture decision records.
- [CONTRIBUTING.md](CONTRIBUTING.md): conventions and definition of done.

## License

Apache-2.0. See [LICENSE](LICENSE).
