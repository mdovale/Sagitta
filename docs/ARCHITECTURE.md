# Architecture

Scope: milestone L1, a meridional fan, then more than one surface. This document is rewritten when the milestone changes. Work beyond L1 is listed by name in [Later items](#later-items) and designed nowhere in this repository.

## Glossary

- **Reference**: the host-side CPU fp64 implementation. Every GPU result is compared against it.
- **Fan**: a set of meridional rays from one field angle and a list of pupil coordinates. L1's first fan is an object at infinity through one surface.
- **Kernel**: a GPU function. The only one is `trace_sphere`, from M1, covering intersection and refraction of one ray.
- **Backend**: one GPU implementation target. Metal and CUDA are both hand-written. Each is built only when its toolchain is present ([ADR-0002](adr/0002-gpu-backends.md)).
- **Kernel spec**: a page in [`docs/kernels/`](kernels/TEMPLATE.md) that defines one kernel's math, inputs, outputs, precision and tests.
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

M0 is the CPU fp64 reference for one meridional ray and one spherical surface ([ADR-0001](adr/0001-language-and-build.md), [VAL-M0-001](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index)). M1 is that trace in fp32 on Metal and on CUDA ([ADR-0002](adr/0002-gpu-backends.md), [trace_sphere](kernels/trace_sphere.md), [VAL-M1-001](VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001)). Both exits are met. The reference functions stay as they are. There is no virtual backend and no batch of rays.

## What L1 builds

L1 traces a meridional fan, then carries a ray to a second surface.

The fan is an object at infinity. The field angle is in degrees, from the angle-sign convention. The entrance pupil is an input disk: a radius and a plane z = constant, centred on the axis. It is not a pupil solved from a stop. A sample has pupil coordinate Py and Px = 0. Its ray passes through (0, Py·radius, z) with direction (0, sin θ, cos θ). `trace_meridional_fan` traces each sample with `intersect_sphere` and `refract`. Finite objects are not in this test.

`l1_meridional_fan_analytic` checks that fan ([VAL-L1-001](VALIDATION.md#val-l1-001-meridional-fan-through-one-surface)). The axis-parallel samples use the VAL-M0-001 closed forms. The off-axis sample uses the reference on the closed-form ray. Tolerances are the VAL-L1-001 bounds.

The same four samples are traced in fp32 by `trace_sphere`, one launch per sample, and compared with the CPU fan ([VAL-L1-002](VALIDATION.md#val-l1-002-fan-parity-for-val-l1-001)). The launch rounds each scalar of the fan's ray and does not renormalize the direction. There is no batch of rays. Tolerances are the VAL-L1-002 bounds.

`trace_meridional_two_surfaces` carries one such ray to a second surface ([VAL-L1-003](VALIDATION.md#val-l1-003-one-ray-through-two-surfaces)). The pupil stays an input. Surface 1 has its vertex at the origin. The thickness places surface 2's vertex at +z, in surface 2's own local frame, with no tilt and no decenter. The outgoing point is shifted by that vertex and the outgoing direction is copied, not renormalized. Surface 2 is `intersect_sphere` and `refract`. The test's first surface is the axis-parallel closed form. Its second surface is a plane, checked with the plane closed form on the transferred ray. Tolerances are the VAL-L1-001 bounds, plus the transfer rows in VAL-L1-003.

`trace_meridional_fan_two_surfaces` traces the VAL-L1-001 samples through those two surfaces ([VAL-L1-004](VALIDATION.md#val-l1-004-meridional-fan-through-two-surfaces)). A and B are one fan. The axis-parallel samples use the VAL-M0-001 closed forms on both surfaces. The 30° sample uses the reference on the closed-form ray, then the plane closed form on that ray. Tolerances are the VAL-L1-001 and VAL-L1-003 bounds.

The same four samples are traced in fp32 by `trace_sphere`, one launch per surface, and compared with that CPU fan ([VAL-L1-005](VALIDATION.md#val-l1-005-fan-parity-for-val-l1-004)). The host subtracts the thickness from the GPU point and copies the GPU direction before the second launch. The direction is not renormalized. There is no batch of rays. Tolerances are the VAL-L1-002 bounds.

## What L1 code must not depend on

The reference library must not depend on a GPU API, Python, a third-party library, a glass catalog, wavelength, file I/O, or global mutable state. Adding a dependency requires the maintainer. A GPU backend, when a later slice adds one, follows the M1 rule: platform SDK only, and no change to the reference made so that the backend matches it.

## Precision

The fan, the two-surface ray and the two-surface fan are computed in fp64 by the reference. The GPU traces reuse the M1 kernel and its flags. The accuracy requirement and the other unset axes in [NUMERICS.md](NUMERICS.md#precision-policy) stay unset. VAL-L1-001 through VAL-L1-005 tolerances are set from the measurement at `213e1d0`, accepted by the maintainer on 2026-12-12.

## Invariants

Violating one of these is a bug.

1. Supremacy holds as stated in [Supremacy](#supremacy), and constitution documents are outside the chain.
2. Clean room: every external source is allowed by [CLEAN_ROOM.md](CLEAN_ROOM.md) and logged in its provenance log. No glass catalog is in scope through L1.
3. Units, coordinates and signs follow [NUMERICS.md](NUMERICS.md). Code does not depend on a convention marked Proposed there.
4. Every claim about correctness, gradients or speed maps to a named test or benchmark. Speed claims require the artifact defined in [BENCHMARKING.md](BENCHMARKING.md).
5. Tolerances are `unset` until a measurement sets them. Nothing loosens a tolerance, skips a test, or edits reference data to make a test pass. Loosening a set tolerance requires the maintainer.
6. The CPU fp64 reference exists for every traced quantity before any GPU implementation of it.
7. When a kernel exists: one written kernel spec, two implementations (Metal and CUDA), and a parity test against the reference. Both implementations are hand-written.
8. GPU error is reported, not tuned away.
9. Public documentation is updated in the same commit as the change that contradicts it.
10. A TODO or TBD in public text carries an id that resolves to an ADR or a roadmap item.

## Later items

Named here without design. Each is one sentence in [ROADMAP.md](ROADMAP.md#later) and is designed only when its milestone starts.

- A license-cleared dispersion model.
- Gradients.
- Spot diagrams, wavefront, geometric MTF, and FFT MTF.
- A published reference design.
- The optimizer.
- A performance report across both backends.
- A real-time viewer.

## Risks (L1)

1. **The pupil is an input.** Nothing in L1 solves an entrance pupil from a stop. A later slice that computes one must not change the meaning of this input.
2. **The off-axis oracle is the reference.** Sample C of VAL-L1-001, and the first surface of sample C of VAL-L1-004, compare the trace with `intersect_sphere` and `refract` on the closed-form ray. That check does not catch a bug shared with the reference. The axis-parallel samples use the VAL-M0-001 closed forms. The second surface of VAL-L1-004 sample C uses the plane closed form on the oracle's ray.
3. **Field is in degrees.** The conversion to radians is part of the reported direction error. That error's tolerance is 8·u.
4. **The L1 tolerances are regression bounds.** The exit is met at `4e5f772`. The measurement at `213e1d0` is the evidence, including the transfer of the GPU hit into the next launch, and the maintainer set the bounds on 2026-12-12. They are not an accuracy requirement.
