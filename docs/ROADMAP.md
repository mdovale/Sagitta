# Roadmap

Milestones run in order. Only the current milestone (M1) is specified in full. M0 is complete and remains the CPU fp64 reference. Each later item is one sentence here and is designed only when its milestone starts. A TODO or TBD in public text points to an id on this page or to an ADR.

## M0

**Status: complete.** One meridional ray, one spherical surface, constant refractive index, CPU fp64, analytic intersection and refraction, one test, and the CMake scaffold. No GPU, no Python, no glass catalog, no gradients.

- Spec: [ARCHITECTURE.md](ARCHITECTURE.md#what-m1-builds) and validation case [VAL-M0-001](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index).
- Build: C++20, CMake, CPU fp64 core, per [ADR-0001](adr/0001-language-and-build.md) (Accepted).
- **Exit criterion:** met. The test `m0_sphere_snell_analytic` builds with CMake, runs, reports its error against the closed-form expected values of VAL-M0-001, and exits 0. Exit 0 means none of its failure conditions occurred: no missing sub-case, no status mismatch, no non-finite value. The tolerance was `unset` at exit. The first measurement then set it, with a rationale recorded in VAL-M0-001.

## M1

**Status: current.** The same case on Metal and on CUDA in fp32, compared with the CPU fp64 reference. The error is reported, not tuned away. The kernel spec page is written with the first kernel. The backend build is [ADR-0002](adr/0002-gpu-backends.md).

- **Exit criterion:** the parity check [VAL-M1-001](VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001) passes on both backends. Its tests are `m1_sphere_snell_parity_metal` and `m1_sphere_snell_parity_cuda`, run from the same commit. Each reports the error against the CPU fp64 reference per quantity, and none of the VAL-M1-001 failure conditions occurs. Tolerances are `unset`; the first measurement sets them.

## Later

One sentence each. No exit criteria, no design.

- **L1.** Trace ray bundles through multi-surface systems.
- **L2.** Add a dispersion model whose data and formulas are license-cleared in the provenance log.
- **L3.** Compute gradients of traced quantities with respect to system parameters.
- **L4.** Produce spot diagrams, wavefront, geometric MTF, and FFT MTF.
- **L5.** Reproduce a published reference design.
- **L6.** Build the lens optimizer.
- **L7.** Publish a performance report across both backends.
- **L8.** Build a real-time viewer.
