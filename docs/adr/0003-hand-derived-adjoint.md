# ADR-0003: Hand-derived adjoint of sphere intersection

- Status: Accepted (test: `l3_sphere_dt_dc_analytic`).
- Date: 2026-12-17
- Roadmap item: [L3](../ROADMAP.md#l3)

## Context

L3 asks for gradients of traced quantities with respect to system parameters. The forward trace `trace_sphere` already exists. The first partial that can be checked is the intersection distance `t` with respect to curvature `c`, on one ray, on the CPU fp64 reference. The probe `l3_sphere_dt_dc_experiment` compares one hand-derived reverse-mode value with central quotients of `intersect_sphere` and exits 0 on Apple clang, GCC 14, and MSVC. That result is what makes this choice.

## Decision

1. The host function is `intersect_sphere_dt_dc(double curvature, Vec3 origin, Vec3 direction)` in `include/sagitta/intersect_adjoint.hpp`. It returns `SphereCurvatureAdjoint`. The partial is CPU fp64, in mm². It is not a GPU kernel. It has no Metal implementation and no CUDA implementation.
2. The body is the reverse-mode adjoint of the root `intersect_sphere` selects. The incoming seed on `t` is 1. The incoming seeds on the intersection point and the normal are 0. The sweep uses F(P₀), B, the discriminant, its square root, q, and the selected root. On a miss, the status is miss and `dt_dc` is a quiet NaN.
3. Enzyme and Slang are not linked, not vendored, and not invoked. This milestone adds no dependency.

Not decided here: an adjoint of refraction, transfer, thickness, index, field, or pupil; a derivative of the intersection point or the normal; a GPU adjoint; an fp32 adjoint; a batch API; a smoothing or masking policy for total internal reflection, aperture clipping, or vignetting; a numeric tolerance. The regression bounds stay the words "to be set by measurement". The accuracy requirement stays unset. This ADR is not a numerics convention.

## Evaluation criteria

- **The forward kernel already exists.** `trace_sphere` stays as it is. `intersect_sphere` keeps its signature and its results.
- **The partial is hand-derived.** The library body is the reverse sweep of the selected root. The checked sample is VAL-M0-001 sub-case A, where that root is F(P₀)/q and the selection is locally constant.
- **No new dependency.** An automatic-differentiation library is not required for this partial. Enzyme and Slang stay comparison points, outside this milestone.

## Consequences

- [VAL-L3-001](../VALIDATION.md#val-l3-001-partial-of-intersection-distance-with-respect-to-curvature) locks the partial on one sample. The probe keeps the kill criterion that authorized this ADR.
- A later measurement may replace the words "to be set by measurement" with a bound. This ADR does not set that bound.
- Revisit this ADR if a later partial cannot be written as a reverse sweep of an existing forward kernel without a dependency.

## Evidence

- The host function and the sweep: PROV-0018 and PROV-0019 in [CLEAN_ROOM.md](../CLEAN_ROOM.md#provenance-log). The intersection algebra is PROV-0002.
- Acceptance: `l3_sphere_dt_dc_analytic`. The probe `l3_sphere_dt_dc_experiment` is the kill criterion recorded in [VALIDATION.md](../VALIDATION.md#probe-l3_sphere_dt_dc_experiment).
