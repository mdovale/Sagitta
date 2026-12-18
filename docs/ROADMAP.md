# Roadmap

Milestones run in order. M0, M1, L1, L2, L3, L4, L5, L6, L7 and L8 are complete. No milestone follows L8. A TODO or TBD in public text points to an id on this page or to an ADR.

## M0

**Status: complete.** One meridional ray, one spherical surface, constant refractive index, CPU fp64, analytic intersection and refraction, one test, and the CMake scaffold. No GPU, no Python, no glass catalog, no gradients.

- Spec: [ARCHITECTURE.md](ARCHITECTURE.md#what-already-stands) and validation case [VAL-M0-001](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index).
- Build: C++20, CMake, CPU fp64 core, per [ADR-0001](adr/0001-language-and-build.md) (Accepted).
- **Exit criterion:** met. The test `m0_sphere_snell_analytic` builds with CMake, runs, reports its error against the closed-form expected values of VAL-M0-001, and exits 0. Exit 0 means none of its failure conditions occurred: no missing sub-case, no status mismatch, no non-finite value. The tolerance was `unset` at exit. The first measurement then set it, with a rationale recorded in VAL-M0-001.

## M1

**Status: complete.** The same case on Metal and on CUDA in fp32, compared with the CPU fp64 reference. The error is reported, not tuned away. The kernel spec page is written with the first kernel. The backend build is [ADR-0002](adr/0002-gpu-backends.md) (Accepted).

- **Exit criterion:** met at `47a4f99`. `m1_sphere_snell_parity_metal` and `m1_sphere_snell_parity_cuda` pass from that commit, each reports the error against the CPU fp64 reference, and none of the failure conditions that applied then occurred. The tolerance was `unset` at that commit. The maintainer then set it, with a rationale recorded in [VAL-M1-001](VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001). The tests now fail a quantity that exceeds that bound.

## L1

**Status: complete.** A meridional fan through one spherical surface, then one ray through two, then that fan through both, on the CPU reference and in fp32. The CPU fp64 fan is [VAL-L1-001](VALIDATION.md#val-l1-001-meridional-fan-through-one-surface). The same four samples are traced in fp32 by the existing kernel, one ray at a time ([VAL-L1-002](VALIDATION.md#val-l1-002-fan-parity-for-val-l1-001)). One CPU fp64 ray through two surfaces is [VAL-L1-003](VALIDATION.md#val-l1-003-one-ray-through-two-surfaces). Those four samples through both surfaces are [VAL-L1-004](VALIDATION.md#val-l1-004-meridional-fan-through-two-surfaces). The same fan in fp32, one launch per surface, is [VAL-L1-005](VALIDATION.md#val-l1-005-fan-parity-for-val-l1-004).

- Spec: [ARCHITECTURE.md](ARCHITECTURE.md#what-already-stands) and validation cases [VAL-L1-001](VALIDATION.md#val-l1-001-meridional-fan-through-one-surface) through [VAL-L1-005](VALIDATION.md#val-l1-005-fan-parity-for-val-l1-004).
- **Exit criterion:** met at `4e5f772`. `l1_two_surface_fan_analytic`, `l1_two_surface_fan_parity_metal` and `l1_two_surface_fan_parity_cuda` pass from that commit. Each reports its error. The tolerance was `unset` at that commit. The measurement at `213e1d0` is the evidence. The maintainer then set the tolerances, with a rationale recorded in [VAL-L1-001](VALIDATION.md#val-l1-001-meridional-fan-through-one-surface) through [VAL-L1-005](VALIDATION.md#val-l1-005-fan-parity-for-val-l1-004). The tests now fail a quantity that exceeds that bound.

## L2

**Status: complete.** A dispersion model whose data and formulas are license-cleared in the provenance log. The host function is `fused_silica_malitson`. It is CPU fp64. It is not a GPU kernel. The trace still takes a constant index.

- Spec: [fused_silica_malitson](kernels/fused_silica_malitson.md) and [VAL-L2-001](VALIDATION.md#val-l2-001-fused-silica-sellmeier-index).
- **Exit criterion:** met. `l2_fused_silica_sellmeier_analytic` reports `|n − n_formula|` against the test's own evaluation of formula 1. The regression bound stays the words "to be set by measurement". The accuracy requirement stays unset.

## L3

**Status: complete.** Compute gradients of traced quantities with respect to system parameters. The host function is `intersect_sphere_dt_dc`. It is the CPU fp64 partial of intersection distance with respect to curvature on one ray. It is not a GPU kernel.

- Spec: [intersect_sphere_dt_dc](kernels/intersect_sphere_dt_dc.md) and [VAL-L3-001](VALIDATION.md#val-l3-001-partial-of-intersection-distance-with-respect-to-curvature).
- **Exit criterion:** met. `l3_sphere_dt_dc_analytic` reports `|dt_dc − dt_formula|` and `|dt_dc − dt_diff|`. Both regression bounds stay the words "to be set by measurement". The accuracy requirement stays unset. The probe `l3_sphere_dt_dc_experiment` keeps its kill criterion.

## L4

**Status: complete.** Produce spot diagrams, wavefront, geometric MTF, and FFT MTF. The host function is `image_quality_meridional`. It is the CPU fp64 spot diagram, wavefront, geometric MTF, and FFT MTF for one meridional fan through one spherical surface. It is not a GPU kernel.

- Spec: [image_quality](kernels/image_quality.md) and [VAL-L4-001](VALIDATION.md#val-l4-001-meridional-image-quality).
- **Exit criterion:** met. `l4_image_quality_analytic` reports the absolute differences. The regression bounds stay the words "to be set by measurement". The accuracy requirement stays unset.

## L5

**Status: complete.** Reproduce a published reference design. The test traces one published plano-convex lens, object at infinity, on axis, through the existing `trace_meridional_two_surfaces`. It is CPU fp64. It adds no library function, no kernel, and no GPU implementation.

- Spec: [reference_design](kernels/reference_design.md) and [VAL-L5-001](VALIDATION.md#val-l5-001-published-plano-convex-lens).
- **Exit criterion:** met. `l5_reference_design_analytic` reports the absolute differences, including `|z_cross - z_cross_formula|`. The regression bounds stay the words "to be set by measurement". The accuracy requirement stays unset.

## L6

**Status: complete.** Build the lens optimizer. The host function is `optimize_plano_curvature`. It searches one curvature of one plano-convex lens, object at infinity, on axis, with a CPU fp64 bracket search. The second surface is the plane. It is not a GPU kernel.

- Spec: [optimize_plano_curvature](kernels/optimize_plano_curvature.md) and [VAL-L6-001](VALIDATION.md#val-l6-001-plano-convex-curvature-search).
- **Exit criterion:** met. `l6_plano_curvature_analytic` reports `|curvature - curvature_formula|` and `|merit - merit_formula|`. The regression bounds stay the words "to be set by measurement". The accuracy requirement stays unset.

## L7

**Status: met at `65a8408`.** Publish a performance report across both backends. The tests `l7_trace_sphere_bench_metal` and `l7_trace_sphere_bench_cuda` time the existing single-ray `trace_sphere` kernel, one ray at a time. The report is the VAL-L7-001 artifact.

- Spec: [trace_sphere](kernels/trace_sphere.md) and [VAL-L7-001](VALIDATION.md#val-l7-001-one-ray-trace_sphere-launch-timing).
- **Exit criterion:** met at `65a840870e0047de0947f11ffac0cd6e5dd8fc9d0a39953054696c7c37b7b936`. Both backend records are [the VAL-L7-001 artifact](../artifacts/VAL-L7-001/2026-12-18_65a8408/README.md). The elapsed tick count stays the words "to be set by measurement". The accuracy requirement stays unset.

## L8

**Status: complete.** Build a real-time viewer. The test `l8_spot_viewer` draws the current spots from `image_quality_meridional` into one offscreen 32 by 32 byte image for two frames. It opens no window. It is not a GPU implementation.

- Spec: [image_quality](kernels/image_quality.md) and [VAL-L8-001](VALIDATION.md#val-l8-001-real-time-spot-image).
- **Exit criterion:** met. `l8_spot_viewer` marks the pixel from the test's own mapping of a fresh call. `|spot_x - spot_x_fresh|` and `|spot_y - spot_y_fresh|` stay the words "to be set by measurement". The accuracy requirement stays unset.

## Later

No milestone follows L8.
