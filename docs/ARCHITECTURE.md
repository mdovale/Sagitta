# Architecture

Scope: milestone M0 only, plus the backend invariant that applies once GPU kernels exist. This document is rewritten when the milestone changes. Work beyond M1 is listed by name in [Later items](#later-items) and designed nowhere in this repository.

## Glossary

- **Reference**: the host-side CPU fp64 implementation. Every GPU result is compared against it.
- **Kernel**: a GPU function that implements one step of the trace (for example, intersection or refraction) for many rays. No kernel exists in M0.
- **Backend**: one GPU implementation target. Two are planned, Metal and CUDA, and both are hand-written. No backend exists in M0.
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

## What M0 builds

A host-side C++20 library, computing in fp64 on the CPU, that traces one meridional ray through one spherical surface (including the plane, c = 0) separating two media of constant refractive index n (incident side) and n′ (transmitted side). Language and build are recorded in [ADR-0001](adr/0001-language-and-build.md) (Accepted).

The trace is specified by validation case [VAL-M0-001](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index), not by a kernel spec. Given a surface curvature c, indices n and n′, a start point P₀ and a unit direction d, the library returns:

- a status: refracted, total internal reflection, or miss (no intersection with the vertex hemisphere at t > 0), with conditions defined in VAL-M0-001;
- unless the status is miss, the intersection distance t, the intersection point P, and the surface unit normal at P;
- when the status is refracted, the refracted unit direction d′.

Inputs are 3-vectors. M0 inputs have zero x components. The test `m0_sphere_snell_analytic` checks these outputs against closed-form expressions and reports the error. M0 is done when that test runs, reports its error, and exits 0 with the tolerance still `unset` ([ROADMAP.md](ROADMAP.md#m0)).

M0 contains the library, the test, and the CMake build. Nothing else is in scope.

## What M0 code must not depend on

- Any GPU API, shading language, or GPU toolchain.
- Any backend abstraction. The abstraction is introduced by M1, when two backends exist, and not before.
- Python, or any language other than C++20 and CMake.
- Any third-party library. The C++ standard library is the only dependency. Adding a test framework or any other dependency requires the maintainer.
- Glass catalogs, dispersion formulas, or any data file. Indices are plain numbers passed in.
- Wavelength. No M0 quantity depends on it.
- File I/O, network, environment variables, or global mutable state in the library.
- Compiler fast-math flags or platform-specific intrinsics.
- Automatic-differentiation tools, and any machine-learning framework.

## Precision

M0 computes every quantity in fp64 and is the reference. All GPU precision choices are axes in [NUMERICS.md](NUMERICS.md#precision-policy). Every GPU value there is `unset`: which quantities are fp32 on GPU, the accuracy requirement per quantity, where compensated or double-single arithmetic is justified, the error budget, and floating-point compiler semantics. The first measurement of each sets it, with a rationale. For VAL-M0-001 the tolerances are set ([VALIDATION.md](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index)) and an fp64 oracle is sufficient.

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

1. **Oracle rounding.** The M0 closed forms are evaluated in fp64, so the reported error mixes implementation error with oracle rounding. The first measurement showed that this is acceptable for VAL-M0-001: the largest errors are about one ulp (NUMERICS axis "Oracle precision"). VAL-M1-001 uses the CPU fp64 reference as its oracle, and how much of that reference's rounding its tolerances absorb is decided by the M1 measurement.
2. **Cancellation in the intersection.** The quadratic root B − √(B² − c·F(P₀)) subtracts nearly equal numbers when c·F(P₀) ≪ B², as derived in [VAL-M0-001](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index). Two sub-cases target it: G (c = 10⁻⁸ mm⁻¹) for cancellation and D (c = 0) for division by c. No sub-case probes near-grazing incidence; the smallest cos I is 0.6. In M1, fp32 makes the same loss larger.
3. **Compiler floating-point semantics.** Contraction into fused multiply-add and similar optimizations may differ between compilers, and between CPU and GPU compilers. Unless flags are recorded, an M1 parity difference cannot be attributed to precision alone. VAL-M0-001 prints the full compile flags (NUMERICS axis "Floating-point compiler semantics", `unset`).
4. **Status disagreement near boundaries.** Near a miss or total-internal-reflection boundary, fp32 can return a different status from the reference. The VAL-M0-001 sub-cases stay far from those boundaries, so in VAL-M1-001 any mismatch fails. How later inputs near a boundary are treated is open.
5. **Two machines for one check.** Metal runs on the Apple machine and CUDA on a separate NVIDIA machine. M1 therefore has two parity tests, one per machine, and needs one measured artifact from each, both from the same commit. Continuous integration is planned and not yet designed.
6. **Differentiation is open.** No method is chosen. It stays undecided until a forward kernel exists.
