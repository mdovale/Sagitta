# Architecture

Scope: milestone L2, one license-cleared dispersion model. This document is rewritten when the milestone changes. Work beyond L2 is listed by name in [Later items](#later-items) and designed nowhere in this repository. stale-as-of 2026-12-17 by l3_sphere_dt_dc_experiment

## Glossary

- **Reference**: the host-side CPU fp64 implementation. Every GPU result is compared against it.
- **Fan**: a set of meridional rays from one field angle and a list of pupil coordinates.
- **Kernel**: a GPU function. The only one is `trace_sphere`, from M1, covering intersection and refraction of one ray.
- **Backend**: one GPU implementation target. Metal and CUDA are both hand-written. Each is built only when its toolchain is present ([ADR-0002](adr/0002-gpu-backends.md)).
- **Kernel spec**: a page in [`docs/kernels/`](kernels/TEMPLATE.md) that defines one kernel's math, inputs, outputs, precision and tests. A host function has a page of the same kind and no GPU implementation.
- **Parity test**: a named test that runs a backend's implementation and reports its error against the reference, per output quantity.
- **Validation case**: a named, specified test in [VALIDATION.md](VALIDATION.md), identified as `VAL-<milestone>-<nnn>`. A case is the spec of its test.
- **Oracle**: an independent source of expected values, such as closed-form expressions or the reference. Test oracles never ship in the runtime.
- **Traced quantity**: any per-ray output of the trace: status, t, P, n̂, d′.
- **Measured artifact**: the recorded output of a run, with the fields listed in [VALIDATION.md](VALIDATION.md#measurement-artifact).
- **ADR**: architecture decision record in [`docs/adr/`](adr/0000-template.md). Accepted requires a named test.
- **The maintainer**: the project owner, who approves constitution changes, tolerance changes, dependencies, and clean-room exceptions.
- **Constitution documents**: [NUMERICS.md](NUMERICS.md), [CLEAN_ROOM.md](CLEAN_ROOM.md), the operating principles in [README.md](../README.md), [CONTRIBUTING.md](../CONTRIBUTING.md), and [LICENSE](../LICENSE).

## Supremacy

1. A test or a measured artifact overrides an ADR. Here "test" means a validation case in [VALIDATION.md](VALIDATION.md) together with the test code that implements it. The case outranks its code: test code that disagrees with its case is a bug, and changing a case's inputs or expected values requires the maintainer.
2. An ADR overrides architecture prose (this document and the milestone sections of [ROADMAP.md](ROADMAP.md)).
3. Constitution documents sit outside this chain. A conflict with a constitution document is resolved by stopping and asking the maintainer, never by rewriting either side in the same commit.

When a change contradicts architecture prose or an ADR, the same commit either updates the contradicted text or stamps the contradicted section as stale. Use `stale-as-of <YYYY-MM-DD> by <test name or ADR id>` when a test or ADR caused the contradiction. Otherwise use `stale-as-of <parent-commit-hash>`, where the hash is the parent of the commit being written, never that commit's own hash. If history is rewritten, update the hash.

## What already stands

M0 is the CPU fp64 reference for one meridional ray and one spherical surface ([ADR-0001](adr/0001-language-and-build.md), [VAL-M0-001](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index)). M1 is that trace in fp32 on Metal and on CUDA ([ADR-0002](adr/0002-gpu-backends.md), [trace_sphere](kernels/trace_sphere.md), [VAL-M1-001](VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001)). Both exits are met.

L1 traces a meridional fan, then a second surface ([VAL-L1-001](VALIDATION.md#val-l1-001-meridional-fan-through-one-surface) through [VAL-L1-005](VALIDATION.md#val-l1-005-fan-parity-for-val-l1-004)). The pupil is an input disk. Field is degrees. The ray direction is (0, sin θ, cos θ) and is not renormalized. GPU fan parity does not rebuild the ray on the device and does not round the field angle before sin and cos. Transfer is P₀₂ = P − (0, 0, τ), direction copied. Thickness is positive toward +z. There is no tilt, no decenter, and no finite-object fan. The reference functions stay as they are. There is no virtual backend and no batch of rays. A later batch API must leave the existing single-ray kernels and their tests behaving as they do now. M0, M1, and L1 tolerances stay as set. They are regression bounds. The accuracy requirement stays unset.

## What L2 adds

`fused_silica_malitson` returns the real refractive index of fused silica at the fixed condition in PROV-0016. Wavelength is in micrometres. The function is CPU fp64. It is a host function, not a GPU kernel. The page [fused_silica_malitson](kernels/fused_silica_malitson.md) records that. It has no Metal or CUDA implementation. It does not call `intersect_sphere`, `refract`, the fan, or the transfer. Those functions keep taking a constant index. This milestone does not call the new function from the trace.

The formula, the closed interval, and the out-of-range rule are [VAL-L2-001](VALIDATION.md#val-l2-001-fused-silica-sellmeier-index). The test `l2_fused_silica_sellmeier_analytic` evaluates that formula itself. `|n − n_formula|` is the regression bound, and the words stay "to be set by measurement". The accuracy requirement for that quantity stays unset.

## What this code must not depend on

The reference library must not depend on a GPU API, Python, a third-party library, a glass catalog, file I/O, or global mutable state. Adding a dependency requires the maintainer. The seven coefficients are literals. The function does not read a data file at run time. A GPU backend follows the M1 rule: platform SDK only, and no change to the reference made so that the backend matches it.

## Precision

The dispersion function is fp64 on the host. The fan, the two-surface trace, and the GPU kernels are unchanged. The accuracy requirement and the other unset axes in [NUMERICS.md](NUMERICS.md#precision-policy) stay unset. VAL-L2-001 does not set a numeric tolerance.

## Invariants

Violating one of these is a bug.

1. Supremacy holds as stated in [Supremacy](#supremacy), and constitution documents are outside the chain.
2. Clean room: every external source is allowed by [CLEAN_ROOM.md](CLEAN_ROOM.md) and logged in its provenance log. The materials are air (n = 1 exactly), media with a constant real refractive index, and fused silica under PROV-0016. There is no glass catalog.
3. Units, coordinates and signs follow [NUMERICS.md](NUMERICS.md). Code does not depend on a convention marked Proposed there.
4. Every claim about correctness, gradients or speed maps to a named test or benchmark. Speed claims require the artifact defined in [BENCHMARKING.md](BENCHMARKING.md).
5. Tolerances are `unset` until a measurement sets them. Nothing loosens a tolerance, skips a test, or edits reference data to make a test pass. Loosening a set tolerance requires the maintainer.
6. The CPU fp64 reference exists for every traced quantity before any GPU implementation of it.
7. When a kernel exists: one written kernel spec, two implementations (Metal and CUDA), and a parity test against the reference. Both implementations are hand-written. `fused_silica_malitson` is not a kernel.
8. GPU error is reported, not tuned away.
9. Public documentation is updated in the same commit as the change that contradicts it.
10. A TODO or TBD in public text carries an id that resolves to an ADR or a roadmap item.

## Later items

Named here without design. Each is one sentence in [ROADMAP.md](ROADMAP.md#later) and is designed only when its milestone starts.

- Gradients of traced quantities with respect to system parameters.
- Spot diagrams, wavefront, geometric MTF, and FFT MTF.
- A published reference design.
- The optimizer.
- A performance report across both backends.
- A real-time viewer.

## Risks

1. **The pupil is an input.** Nothing in L1 solves an entrance pupil from a stop. A later calculation must not change the meaning of the pupil input.
2. **The off-axis oracle is the reference.** An off-axis check against `intersect_sphere` and `refract` does not catch a bug shared with the reference.
3. **Field is in degrees.** The conversion to radians is part of the reported direction error. That error's tolerance is 8·u.
4. **Set tolerances are regression bounds.** M0, M1, and L1 bounds stay as the maintainer set them. They are not an accuracy requirement. [ADR-0002](adr/0002-gpu-backends.md) stays Accepted.
5. **VAL-L2-001 shares its formula with the test.** `|n − n_formula|` compares the host function with the test's own evaluation of formula 1. That check does not catch a misreading copied into both. This case adds no second, tabulated index.
