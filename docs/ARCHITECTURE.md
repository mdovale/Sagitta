# Architecture

Scope: milestone L8, the current spots drawn into an offscreen image. This document is rewritten when the milestone changes. No milestone follows L8.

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

L3 is `intersect_sphere_dt_dc`, the partial of the intersection distance `t` with respect to curvature `c` on one ray. `t` is in mm. `c` is in mm⁻¹. The partial is in mm². The function is CPU fp64. It is a host function, not a GPU kernel ([intersect_sphere_dt_dc](kernels/intersect_sphere_dt_dc.md)). It has no Metal or CUDA implementation. It does not call `refract`, the fan, the transfer, or `fused_silica_malitson`. `intersect_sphere`, `refract`, the fan, the transfer, and `trace_sphere` keep their signatures and their results. The derivative is the reverse-mode adjoint of the root `intersect_sphere` selects. [ADR-0003](adr/0003-hand-derived-adjoint.md) is Accepted. [VAL-L3-001](VALIDATION.md#val-l3-001-partial-of-intersection-distance-with-respect-to-curvature) is the test `l3_sphere_dt_dc_analytic`. `|dt_dc − dt_formula|` and `|dt_dc − dt_diff|` stay the words "to be set by measurement". The accuracy requirement stays unset. The probe `l3_sphere_dt_dc_experiment` keeps its kill criterion.

L4 is `image_quality_meridional`, which produces the spot diagram, the wavefront, the geometric MTF, and the FFT MTF for one meridional fan through one spherical surface. The function is CPU fp64. It is a host function, not a GPU kernel. The page [image_quality](kernels/image_quality.md) records that. It has no Metal or CUDA implementation. It does not call `fused_silica_malitson` or `intersect_sphere_dt_dc`. Each pupil coordinate is one call to `trace_meridional_ray`. `intersect_sphere`, `refract`, `meridional_ray_at_infinity`, `trace_meridional_ray`, the fan, the transfer, `trace_sphere`, and the adjoint keep their signatures and their results. [ADR-0004](adr/0004-reference-sphere-and-mtf.md) is Accepted.

The checked fan is field 0. The reference sphere is centred at the paraxial image point (0, 0, n′/((n′−n)c)). Its radius is the distance from that point to the axial reference point, which is an input. The image plane is z = z_i and does not refract. The spot coordinate is the image-plane (x, y). Image-space propagation uses the refracted direction as `refract` returned it. OPD is OPL(ray) − OPL(chief ray). Geometric MTF and FFT MTF are the sums on the kernel page, divided by the zero-frequency value. No FFT library is called.

[VAL-L4-001](VALIDATION.md#val-l4-001-meridional-image-quality) is the test `l4_image_quality_analytic`. The regression bounds stay the words "to be set by measurement". The accuracy requirement stays unset.

## What L5 adds

L5 is one CPU fp64 test of one published plano-convex lens. The object is at infinity and the ray is on axis. The trace is the existing function `trace_meridional_two_surfaces`. The case adds no library function, no kernel, and no GPU implementation. The page [reference_design](kernels/reference_design.md) records that. The test does not call `fused_silica_malitson`, `image_quality_meridional`, or `intersect_sphere_dt_dc`. It does not change `intersect_sphere`, `refract`, `meridional_ray_at_infinity`, `trace_meridional_ray`, the fan, the transfer, `trace_sphere`, or the adjoint.

The design is problem 1(k) in Southall, *Mirrors, Prisms and Lenses* (1923), recorded as PROV-0022. The curved surface is first and convex toward the incident light, so `R = +50` mm and `c = 1.0/50.0` mm⁻¹. The second surface is the plane, `c₂ = 0`. Thickness is `τ = 50` mm, positive toward +z. The glass index is `n′ = 1.5`. Air on both sides is `n = 1` and `n″ = 1`. The pupil is an input disk: field 0 degrees, radius 10 mm, plane −10 mm, and `Py = 1`. The performance number is `z_cross`, in mm, the distance from the second vertex to the axis crossing of the outgoing ray. The test recomputes that distance from the published prescription. The book's paraxial answer row is not that number.

[VAL-L5-001](VALIDATION.md#val-l5-001-published-plano-convex-lens) is the test `l5_reference_design_analytic`. The regression bounds stay the words "to be set by measurement". The accuracy requirement stays unset.

## What L6 adds

L6 is `optimize_plano_curvature`, a CPU fp64 host function that searches the first-surface curvature of one plano-convex lens. The second surface is the plane, `c₂ = 0`, fixed inside the function. The object is at infinity and the ray is on axis. Each evaluation calls `trace_meridional_two_surfaces` and no other trace. The function is not a GPU kernel. The page [optimize_plano_curvature](kernels/optimize_plano_curvature.md) records that. It has no Metal implementation and no CUDA implementation. It does not call `fused_silica_malitson`, `image_quality_meridional`, or `intersect_sphere_dt_dc`. It does not change `intersect_sphere`, `refract`, `meridional_ray_at_infinity`, `trace_meridional_ray`, the fan, the transfer, `trace_sphere`, or the adjoint.

The lens is the VAL-L5-001 prescription with the curvature left free. The search bracket is `[0.01, 0.03]` mm⁻¹. The merit is the square of the error in the outgoing meridional direction cosine, or a quiet NaN on a miss or on total internal reflection. The target is the test's own closed-form `M₂` at `c* = 1.0/50.0`. The function does not contain that closed form and does not receive `c*`. The book's paraxial answer row is not an expected value. This exit states no convergence rate.

[VAL-L6-001](VALIDATION.md#val-l6-001-plano-convex-curvature-search) is the test `l6_plano_curvature_analytic`. `|curvature - curvature_formula|` and `|merit - merit_formula|` stay the words "to be set by measurement". The accuracy requirement stays unset.

## What L7 adds

L7 times the existing `trace_sphere` kernel on Metal and on CUDA. The workload launches that kernel one ray at a time, seven VAL-M0-001 sub-cases per repetition, in the order `m1_parity::make_sub_cases` already uses. It adds no batch API and no public library function. It does not change `trace_sphere`, `trace_sphere_metal`, `trace_sphere_cuda`, or the inputs, expected values, or tolerances of VAL-M0-001 through VAL-L6-001.

The clock is `std::chrono::steady_clock`. The host interval includes the wait the existing launch already performs. The test does not move that wait, hoist the setup, or add a device timestamp. [VAL-L7-001](VALIDATION.md#val-l7-001-one-ray-trace_sphere-launch-timing) is the tests `l7_trace_sphere_bench_metal` and `l7_trace_sphere_bench_cuda`. The optical comparison uses the VAL-M1-001 bounds, unchanged. The elapsed tick count stays the words "to be set by measurement". The accuracy requirement stays unset.

The report is recorded at [VAL-L7-001](../artifacts/VAL-L7-001/2026-12-18_65a8408/README.md), one record for each backend, measured at `65a840870e0047de0947f11ffac0cd6e5dd8fc9d0a39953054696c7c37b7b936`. The Mac and MAGI-PC differ in hardware and in software, so a comparison of those records cannot be attributed to the backend alone. The report does not rank the backends.

## What L8 adds

L8 draws the spot coordinates `image_quality_meridional` already returns into one offscreen image. The image is a 32 by 32 array of bytes in the test `l8_spot_viewer`. Byte 0 is clear. Byte 1 is a mark. The image is that array. It is not a window, not a file, and not a Metal texture. The test links `sagitta::core` only. It is not a public function. It has no Metal implementation and no CUDA implementation. It does not change `image_quality_meridional` or any other function. It does not change the inputs, expected values, or tolerances of VAL-M0-001 through VAL-L7-001.

The frame loop runs twice, and both iterations run the same body. Each iteration reads that iteration's pupil span, calls `image_quality_meridional`, clears the image, and marks the current spots. Frame 1 uses pupil coordinates −1, 0, and 1. Frame 2 uses 0. The other scalars are the VAL-L4-001 fan. The test opens no window. The executable prints no time and no frame rate. No milestone follows L8.

[VAL-L8-001](VALIDATION.md#val-l8-001-real-time-spot-image) is the test `l8_spot_viewer`. The test maps a fresh call with its own copy of the pixel formula. `|spot_x - spot_x_fresh|` and `|spot_y - spot_y_fresh|` stay the words "to be set by measurement". The accuracy requirement stays unset. The mapping constants are not tolerances.

## What this code must not depend on

The reference library must not depend on a GPU API, Python, a third-party library, an automatic-differentiation library, an FFT library, a glass catalog, file I/O, or global mutable state. Adding a dependency requires the maintainer. The seven dispersion coefficients are literals. That function does not read a data file at run time. The curvature adjoint calls no external library. The image-quality sums are direct. A GPU backend follows the M1 rule: platform SDK only, and no change to the reference made so that the backend matches it. The L5 case adds no dependency and no library function. The L6 search adds no dependency. The L7 benchmark adds no dependency and no library function. The L8 viewer adds no dependency, no window library, and no library function.

## Precision

The dispersion function, the curvature adjoint, the image-quality products, and the curvature search are fp64 on the host. The fan, the two-surface trace, and the GPU kernels are unchanged. L5 is that existing two-surface trace, CPU fp64, with no new function. L6 is the bracket search, CPU fp64, with no GPU implementation. The accuracy requirement and the other unset axes in [NUMERICS.md](NUMERICS.md#precision-policy) stay unset. VAL-L2-001, VAL-L3-001, VAL-L4-001, VAL-L5-001, and VAL-L6-001 do not set a numeric tolerance. VAL-L7-001 does not set a numeric tick tolerance. Its optical bounds stay the VAL-M1-001 bounds. VAL-L8-001 does not set a numeric tolerance. The mapping constants are not tolerances.

## Invariants

Violating one of these is a bug.

1. Supremacy holds as stated in [Supremacy](#supremacy), and constitution documents are outside the chain.
2. Clean room: every external source is allowed by [CLEAN_ROOM.md](CLEAN_ROOM.md) and logged in its provenance log. The materials are air (n = 1 exactly), media with a constant real refractive index, and fused silica under PROV-0016. There is no glass catalog.
3. Units, coordinates and signs follow [NUMERICS.md](NUMERICS.md). Code does not depend on a convention marked Proposed there.
4. Every claim about correctness, gradients or speed maps to a named test or benchmark. Speed claims require the artifact defined in [BENCHMARKING.md](BENCHMARKING.md).
5. Tolerances are `unset` until a measurement sets them. Nothing loosens a tolerance, skips a test, or edits reference data to make a test pass. Loosening a set tolerance requires the maintainer.
6. The CPU fp64 reference exists for every traced quantity before any GPU implementation of it.
7. When a kernel exists: one written kernel spec, two implementations (Metal and CUDA), and a parity test against the reference. Both implementations are hand-written. `fused_silica_malitson`, `intersect_sphere_dt_dc`, `image_quality_meridional`, and `optimize_plano_curvature` are not kernels.
8. GPU error is reported, not tuned away.
9. Public documentation is updated in the same commit as the change that contradicts it.
10. A TODO or TBD in public text carries an id that resolves to an ADR or a roadmap item.

## Later items

No milestone follows L8.

## Risks

1. **The pupil is an input.** Nothing in L1 solves an entrance pupil from a stop. A later calculation must not change the meaning of the pupil input.
2. **The off-axis oracle is the reference.** An off-axis check against `intersect_sphere` and `refract` does not catch a bug shared with the reference.
3. **Field is in degrees.** The conversion to radians is part of the reported direction error. That error's tolerance is 8·u.
4. **Set tolerances are regression bounds.** M0, M1, and L1 bounds stay as the maintainer set them. They are not an accuracy requirement. [ADR-0002](adr/0002-gpu-backends.md) stays Accepted.
5. **VAL-L2-001 shares its formula with the test.** `|n − n_formula|` compares the host function with the test's own evaluation of formula 1. That check does not catch a misreading copied into both. This case adds no second, tabulated index.
6. **A shared derivative can hide.** `|dt_dc − dt_diff|` compares the adjoint with a central quotient of `intersect_sphere`. A bug shared with that function keeps the difference small. `|dt_dc − dt_formula|` compares the adjoint with the analytic test's own derivative of the axis-parallel closed form on sub-case A. The library body is the reverse sweep on the kernel page. VAL-L3-001 sets no numeric tolerance.
7. **A shared sum can hide.** `|z_image − z_formula|`, the radius difference, the spot differences, and the OPD differences compare the library with the analytic test's own paraxial quotient, plane, and sphere. The MTF differences compare the library sums with the test's own sums. A misreading copied into both keeps a difference small. The library body is the trace plus those sums on the kernel page. VAL-L4-001 sets no numeric tolerance.
8. **A shared trace can hide.** The point and direction differences compare the library with the test's own axis-parallel form, transfer, and plane form. A bug shared with `intersect_sphere` and `refract` keeps those differences small. That limit is the one already recorded for the VAL-M0-001 algebra. The quotient for `z_cross` is written in the test for both the library point and direction and the closed form, so a mistake in that quotient alone stays small. The point and direction comparisons do not use that quotient. The book's paraxial cardinal-point row is a different quantity from this finite-height ray, so agreement with that row is not evidence about `z_cross`. VAL-L5-001 sets no numeric tolerance.
9. **A shared direction can hide, and the plane merit ignores the point.** A bug shared with `intersect_sphere` and `refract` can move the traced direction and, if the same algebra is copied into the test, the target. That limit is the one already recorded for the VAL-M0-001 algebra. The merit uses the outgoing direction cosine. For this plane second surface, `M₂` does not use the hit point, so a transfer error that changes only the point can leave the merit unchanged. VAL-L5-001 compares that point. The test checks the first two sample locations and the argmin inside the reported bracket. It does not replay the later bracket nodes. A body that skips the stated update can still satisfy those checks. The kernel page requires the update. VAL-L6-001 sets no numeric tolerance. This exit states no convergence rate.
10. **The host interval is not device-only kernel time.** The existing launch creates its device objects on every call and waits before it returns. A reader who treats the tick count as device-only kernel time is reading a quantity this report does not claim. The VAL-M1-001 comparison can share a bug with `intersect_sphere` and `refract`. That limit is the one already recorded for that algebra. A comparison of the two backend records cannot be attributed to the backend alone, because the machines differ in hardware and in software. VAL-L7-001 sets no numeric tick tolerance.
11. **A shared pixel formula can hide.** The test maps a fresh call with its own copy of the pixel formula. A typo copied into both copies keeps the mark on the expected pixel. VAL-L4-001 remains the optical comparison and is unchanged. `|spot_x - spot_x_fresh|` compares the millimetres the viewer mapped with that fresh call. While that bound stays the words "to be set by measurement", the size of a finite difference does not fail the test. A miss of the expected pixel does. VAL-L8-001 sets no numeric tolerance.
