# Architecture

Scope: milestone L3, the partial of intersection distance with respect to curvature on one ray. This document is rewritten when the milestone changes. Work beyond L3 is listed by name in [Later items](#later-items) and designed nowhere in this repository.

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

L2 is `fused_silica_malitson`, the real refractive index of fused silica at the fixed condition in PROV-0016. Wavelength is in micrometres. The function is CPU fp64. It is a host function, not a GPU kernel ([fused_silica_malitson](kernels/fused_silica_malitson.md)). It has no Metal or CUDA implementation. It does not call `intersect_sphere`, `refract`, the fan, or the transfer. Those functions keep taking a constant index. The trace does not call it. [VAL-L2-001](VALIDATION.md#val-l2-001-fused-silica-sellmeier-index) is the test `l2_fused_silica_sellmeier_analytic`. `|n − n_formula|` stays the words "to be set by measurement". The accuracy requirement for that quantity stays unset.

## What L3 adds

`intersect_sphere_dt_dc` returns the partial of the intersection distance `t` with respect to curvature `c` for one ray. `t` is in mm. `c` is in mm⁻¹. The partial is in mm². The function is CPU fp64. It is a host function, not a GPU kernel. The page [intersect_sphere_dt_dc](kernels/intersect_sphere_dt_dc.md) records that. It has no Metal or CUDA implementation. It does not call `refract`, the fan, the transfer, or `fused_silica_malitson`. `intersect_sphere`, `refract`, the fan, the transfer, and `trace_sphere` keep their signatures and their results. [ADR-0003](adr/0003-hand-derived-adjoint.md) is Accepted.

The derivative is the reverse-mode adjoint of the root `intersect_sphere` selects. The incoming seed on `t` is 1. The incoming seeds on the intersection point and the normal are 0. The sweep uses F(P₀), B, the discriminant, its square root, q, and the selected root. On VAL-M0-001 sub-case A that root is F(P₀)/q, and the comparisons that select it are locally constant, so the sweep differentiates the selected expression. On a miss the partial is a quiet NaN. This milestone does not check a miss.

[VAL-L3-001](VALIDATION.md#val-l3-001-partial-of-intersection-distance-with-respect-to-curvature) is the test `l3_sphere_dt_dc_analytic`. `|dt_dc − dt_formula|` and `|dt_dc − dt_diff|` stay the words "to be set by measurement". The accuracy requirement stays unset. The probe `l3_sphere_dt_dc_experiment` keeps its kill criterion.

## What this code must not depend on

The reference library must not depend on a GPU API, Python, a third-party library, an automatic-differentiation library, a glass catalog, file I/O, or global mutable state. Adding a dependency requires the maintainer. The seven dispersion coefficients are literals. That function does not read a data file at run time. The curvature adjoint calls no external library. A GPU backend follows the M1 rule: platform SDK only, and no change to the reference made so that the backend matches it.

## Precision

The dispersion function and the curvature adjoint are fp64 on the host. The fan, the two-surface trace, and the GPU kernels are unchanged. The accuracy requirement and the other unset axes in [NUMERICS.md](NUMERICS.md#precision-policy) stay unset. VAL-L2-001 and VAL-L3-001 do not set a numeric tolerance.

## Invariants

Violating one of these is a bug.

1. Supremacy holds as stated in [Supremacy](#supremacy), and constitution documents are outside the chain.
2. Clean room: every external source is allowed by [CLEAN_ROOM.md](CLEAN_ROOM.md) and logged in its provenance log. The materials are air (n = 1 exactly), media with a constant real refractive index, and fused silica under PROV-0016. There is no glass catalog.
3. Units, coordinates and signs follow [NUMERICS.md](NUMERICS.md). Code does not depend on a convention marked Proposed there.
4. Every claim about correctness, gradients or speed maps to a named test or benchmark. Speed claims require the artifact defined in [BENCHMARKING.md](BENCHMARKING.md).
5. Tolerances are `unset` until a measurement sets them. Nothing loosens a tolerance, skips a test, or edits reference data to make a test pass. Loosening a set tolerance requires the maintainer.
6. The CPU fp64 reference exists for every traced quantity before any GPU implementation of it.
7. When a kernel exists: one written kernel spec, two implementations (Metal and CUDA), and a parity test against the reference. Both implementations are hand-written. `fused_silica_malitson` and `intersect_sphere_dt_dc` are not kernels.
8. GPU error is reported, not tuned away.
9. Public documentation is updated in the same commit as the change that contradicts it.
10. A TODO or TBD in public text carries an id that resolves to an ADR or a roadmap item.

## Later items

Named here without design. Each is one sentence in [ROADMAP.md](ROADMAP.md#later) and is designed only when its milestone starts.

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
6. **A shared derivative can hide.** `|dt_dc − dt_diff|` compares the adjoint with a central quotient of `intersect_sphere`. A bug shared with that function keeps the difference small. `|dt_dc − dt_formula|` compares the adjoint with the analytic test's own derivative of the axis-parallel closed form on sub-case A. The library body is the reverse sweep on the kernel page. VAL-L3-001 sets no numeric tolerance.
