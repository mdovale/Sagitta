# Architecture

Scope: milestone M1, complete: the CPU fp64 reference and the first GPU kernels. This document is rewritten when the next milestone starts. Work beyond M1 is listed by name in [Later items](#later-items) and designed nowhere in this repository.

## Glossary

- **Reference**: the host-side CPU fp64 implementation. Every GPU result is compared against it.
- **Kernel**: a GPU function that implements the VAL-M0-001 trace. M1 has one, `trace_sphere`, covering intersection and refraction together.
- **Backend**: one GPU implementation target. Metal and CUDA are both hand-written. Each is built only when its toolchain is present ([ADR-0002](adr/0002-gpu-backends.md)).
- **Kernel spec**: a page in [`docs/kernels/`](kernels/TEMPLATE.md) that defines one kernel's math, inputs, outputs, precision and tests. It is written in the same commit as the first code that implements it.
- **Parity test**: a named test that runs a backend's implementation and reports its error against the reference, per output quantity. One parity test may cover several kernels.
- **Validation case**: a named, specified test in [VALIDATION.md](VALIDATION.md), identified as `VAL-<milestone>-<nnn>`. A case is the spec of its test.
- **Oracle**: an independent source of expected values, such as closed-form expressions or the reference. Test oracles never ship in the runtime.
- **Traced quantity**: any per-ray output of the trace: status, t, P, n̂, d′.
- **Double-single arithmetic**: representing one value as an unevaluated sum of two fp32 numbers to extend precision. Compensated arithmetic is the broader family of error-tracking summation and products.
- **Measured artifact**: the recorded output of a run, with the fields listed in [VALIDATION.md](VALIDATION.md#measurement-artifact) for correctness, and additionally in [BENCHMARKING.md](BENCHMARKING.md#required-artifact) for performance.
- **ADR**: architecture decision record in [`docs/adr/`](adr/0000-template.md). Statuses: Proposed, Accepted, Superseded. Accepted requires a named test. Kernel specs use the same statuses.
- **The maintainer**: the project owner, who approves constitution changes, tolerance changes, dependencies, and clean-room exceptions.
- **Dev machines**: an Apple Silicon machine (for Metal) and a separate machine with an NVIDIA GPU (for CUDA). Their exact configuration is recorded in each measured artifact, not here.
- **Constitution documents**: [NUMERICS.md](NUMERICS.md), [CLEAN_ROOM.md](CLEAN_ROOM.md), the operating principles in [README.md](../README.md), [CONTRIBUTING.md](../CONTRIBUTING.md), and [LICENSE](../LICENSE).
- **Meridional ray**, **direction cosines**, **curvature**, **sign conventions**: defined in [NUMERICS.md](NUMERICS.md).

## Supremacy

1. A test or a measured artifact overrides an ADR. Here "test" means a validation case in [VALIDATION.md](VALIDATION.md) together with the test code that implements it. The case outranks its code: test code that disagrees with its case is a bug, and changing a case's inputs or expected values requires the maintainer.
2. An ADR overrides architecture prose (this document and the M0/M1 sections of [ROADMAP.md](ROADMAP.md)).
3. Constitution documents sit outside this chain. A conflict with a constitution document is resolved by stopping and asking the maintainer, never by rewriting either side in the same commit.

When a change contradicts architecture prose or an ADR, the same commit either updates the contradicted text or stamps the contradicted section as stale. Use `stale-as-of <YYYY-MM-DD> by <test name or ADR id>` when a test or ADR caused the contradiction. Otherwise use `stale-as-of <parent-commit-hash>`, where the hash is the parent of the commit being written, never that commit's own hash. If history is rewritten, update the hash.

## What M1 builds

M1 keeps the CPU fp64 reference and adds the same trace on Metal and on CUDA, computed in fp32. The reference language and build are [ADR-0001](adr/0001-language-and-build.md) (Accepted). The GPU build is [ADR-0002](adr/0002-gpu-backends.md) (Accepted).

The reference is a host-side C++20 library. Given a surface curvature c, indices n and n′, a start point P₀ and a unit direction d, it returns:

- a status: refracted, total internal reflection, or miss (no intersection with the vertex hemisphere at t > 0), with conditions defined in [VAL-M0-001](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index);
- unless the status is miss, the intersection distance t, the intersection point P, and the surface unit normal at P;
- when the status is refracted, the refracted unit direction d′.

Inputs are 3-vectors. The traced inputs have zero x components. The test `m0_sphere_snell_analytic` checks the reference against closed forms and reports the error. That test has met the M0 exit criterion ([ROADMAP.md](ROADMAP.md#m0)).

The GPU kernel is one function, `trace_sphere`, specified in [trace_sphere.md](kernels/trace_sphere.md). It rounds each input scalar to fp32 and returns the same quantities. `m1_sphere_snell_parity_metal` and `m1_sphere_snell_parity_cuda` compare those results with the reference and report the error. The M1 exit criterion is met ([ROADMAP.md](ROADMAP.md#m1)). The tolerances are set in [VAL-M1-001](VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001).

The reference functions stay as they are. M1 adds the result struct and one launch function per backend named in ADR-0002. There is no virtual interface and no batch of rays.

## What M1 code must not depend on

The reference library must not depend on:

- Any GPU API, shading language, or GPU toolchain.
- Python, or any language other than C++20 and CMake.
- Any third-party library. The C++ standard library is the only dependency of the reference. Adding a test framework or any other dependency requires the maintainer.
- Glass catalogs, dispersion formulas, or any data file. Indices are plain numbers passed in.
- Wavelength. No quantity through M1 depends on it.
- File I/O, network, environment variables, or global mutable state.
- Compiler fast-math flags or platform-specific intrinsics in the reference.
- Automatic-differentiation tools, and any machine-learning framework.

A GPU backend may link its platform SDK, Metal.framework or the CUDA toolkit, and must not depend on:

- A third-party wrapper around that SDK.
- Any machine-learning or automatic-differentiation framework.
- A change to the reference made so that a backend matches it.
- Global mutable state.

## Precision

The reference computes every quantity in fp64. The M1 kernels compute the trace in fp32. Every GPU value in [NUMERICS.md](NUMERICS.md#precision-policy) is still `unset`: which quantities are stored in fp32, the accuracy requirement per quantity, where compensated or double-single arithmetic is justified, and the error budget. The kernel spec sets the GPU floating-point flags. The first measurement of each axis sets it, with a rationale. For VAL-M0-001 the tolerances are set ([VALIDATION.md](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index)) and an fp64 oracle is sufficient. VAL-M1-001 tolerances are set. The GPU axes in NUMERICS stay `unset`.

## Invariants

Violating one of these is a bug.

1. Supremacy holds as stated in [Supremacy](#supremacy), and constitution documents are outside the chain.
2. Clean room: every external source is allowed by [CLEAN_ROOM.md](CLEAN_ROOM.md) and logged in its provenance log. No glass catalog is in scope through M1.
3. Units, coordinates and signs follow [NUMERICS.md](NUMERICS.md). Code does not depend on a convention marked Proposed there.
4. Every claim about correctness, gradients or speed maps to a named test or benchmark. Speed claims require the artifact defined in [BENCHMARKING.md](BENCHMARKING.md).
5. Tolerances are `unset` until a measurement sets them. Nothing loosens a tolerance, skips a test, or edits reference data to make a test pass. Loosening a set tolerance requires the maintainer.
6. The CPU fp64 reference exists for every traced quantity before any GPU implementation of it.
7. When kernels exist: one written kernel spec, two implementations (Metal and CUDA), and a parity test per kernel against the reference. A kernel without all three is incomplete. Both implementations are hand-written; no high-level machine-learning framework is in the runtime. Such frameworks may appear only as test oracles.
8. GPU error is reported, not tuned away. A parity result is recorded as measured, even when it is larger than hoped.
9. Public documentation is updated in the same commit as the change that contradicts it (see [Supremacy](#supremacy) for the `stale-as-of` alternative).
10. A TODO or TBD in public text carries an id that resolves to an ADR in [`docs/adr/`](adr/0000-template.md) or an item in [ROADMAP.md](ROADMAP.md).

## Later items

Named here without design. Each is one sentence in [ROADMAP.md](ROADMAP.md#later) and is designed only when its milestone starts.

- Ray bundles and multi-surface systems.
- A license-cleared dispersion model.
- Gradients.
- Spot diagrams, wavefront, geometric MTF, and FFT MTF.
- A published reference design.
- The optimizer.
- A performance report across both backends.
- A real-time viewer.

## Risks and open questions (M0 and M1 only)

Ranked by expected impact on M0 and M1.

1. **Oracle rounding.** The M0 closed forms are evaluated in fp64, so the reported error mixes implementation error with oracle rounding. The first measurement showed that this is acceptable for VAL-M0-001: the largest errors are about one ulp (NUMERICS axis "Oracle precision"). VAL-M1-001 uses the CPU fp64 reference as its oracle. Its regression bounds are set. The accuracy requirement in NUMERICS stays `unset`.
2. **Cancellation in the intersection.** The quadratic root B − √(B² − c·F(P₀)) subtracts nearly equal numbers when c·F(P₀) ≪ B², as derived in [VAL-M0-001](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index). Two sub-cases target it: G (c = 10⁻⁸ mm⁻¹) for cancellation and D (c = 0) for division by c. No sub-case probes near-grazing incidence; the smallest cos I is 0.6. In M1, fp32 makes the same loss larger.
3. **Compiler floating-point semantics.** Contraction into fused multiply-add and similar optimizations may differ between compilers, and between CPU and GPU compilers. Unless flags are recorded, an M1 parity difference cannot be attributed to precision alone. VAL-M0-001 prints the full compile flags. The M1 kernel spec sets the GPU flags, and each parity test prints them (NUMERICS axis "Floating-point compiler semantics", `unset`).
4. **Status disagreement near boundaries.** Near a miss or total-internal-reflection boundary, fp32 can return a different status from the reference. The VAL-M0-001 sub-cases stay far from those boundaries, so in VAL-M1-001 any mismatch fails. How later inputs near a boundary are treated is open.
5. **Two machines for one check.** Metal runs on the Apple machine and CUDA on a separate NVIDIA machine. M1 therefore has two parity tests, one per machine. The first measurement of both, from one commit, is recorded with VAL-M1-001. Continuous integration is planned and not yet designed.
6. **Differentiation is open.** No method is chosen. It stays undecided until a forward kernel exists.
