# Numerics

This is a constitution document. It changes rarely, and only with the maintainer. A conflict between this document and any other document, test or ADR is resolved by stopping and asking the maintainer, not by rewriting either side in the same commit. See [ARCHITECTURE.md](ARCHITECTURE.md#supremacy) for the supremacy chain.

Status labels: **Decided** means accepted by the maintainer. **Proposed** means drafted but not yet accepted by the maintainer; code must not depend on a Proposed convention. **Deferred** means intentionally unspecified until the named roadmap item. **unset** marks a number with no value yet.

## Conventions

| Topic | Convention | Status |
|---|---|---|
| Length unit | Millimetre (mm). Curvature in mm⁻¹. Optical path length in mm. | Decided |
| Wavelength unit | Micrometre (µm). Through M1 every refractive index is constant, so no computed quantity depends on wavelength. | Decided |
| Coordinate system | Right-handed Cartesian (x, y, z). The optical axis is the z axis. Light initially travels toward +z. The meridional plane is the y–z plane (x = 0). | Decided |
| Surface frame | Each surface has a local frame with its origin at the surface vertex and its z axis along the optical axis. Through M1 there is one surface, its vertex is the global origin, and the local and global frames coincide. | Decided |
| Radius sign | R > 0 when the centre of curvature lies at +z from the vertex; R < 0 when it lies at −z. Curvature c = 1/R; a plane has c = 0. | Decided |
| Thickness sign | A thickness is positive when the next vertex lies at +z from the current one. | Decided |
| Angle sign | A ray angle θ is measured from the +z axis and is positive when the ray heads toward +y. | Decided |
| Ray direction | Directions are unit direction cosines (L, M, N) with L² + M² + N² = 1. | Decided |
| Field | For an object at infinity, field is an angle in degrees, with sign following the angle-sign convention. For a finite object, field is an object height in mm. | Decided |
| Pupil | Pupil coordinates are normalized entrance-pupil coordinates (Px, Py) on the unit disk, with Py along +y. | Decided |
| OPD sign | OPD = OPL(ray) − OPL(chief ray), both measured to the reference sphere. Positive OPD means the ray lags the chief ray. | Decided |
| MTF | MTF values are divided by the value at zero spatial frequency, so that value is 1. | Decided |
| Reference sphere | The reference sphere is centred at the paraxial image point (0, 0, n′/((n′−n)c)) of an object at infinity through one spherical surface, and its radius is the distance from that point to an axial reference point in image space. | Decided |

### One meridional ray (M0 parameterization)

A meridional ray is a start point P₀ = (0, y₀, z₀) in mm and a direction d = (0, M, N) with M² + N² = 1. In terms of the angle-sign convention, M = sin θ and N = cos θ. Points on the ray are P(t) = P₀ + t·d. Because d is a unit vector, t is geometric path length in mm, and the optical path length of a segment in a medium of index n is n·t. Refractive indices are real, dimensionless and constant through M1. "Air" means n = 1 exactly through M1. Field and pupil are defined above but unused through M1, because M0 and M1 trace a single ray whose P₀ and d are given directly.

The dispersion model is [VAL-L2-001](VALIDATION.md#val-l2-001-fused-silica-sellmeier-index).

### Deferred

- The index sign after a reflection is deferred until a reflecting surface is introduced, which happens after M1 (multi-surface systems, [L1](ROADMAP.md#later), at the earliest).

## Precision policy

The M1 kernels compute the trace in fp32. Metal has no `double` type, so there is no fp64 to compile for that backend (Metal Shading Language Specification 4.1, section 2.1, <https://developer.apple.com/metal/Metal-Shading-Language-Specification.pdf>). The feature-set tables list no double-precision feature, and they place the M5 series in Apple10 (Metal Feature Set Tables, document date 2026-10-23, <https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf>). On the GeForce RTX 4090 the FP64 rate is 1/64 of the FP32 rate (NVIDIA Ada GPU architecture whitepaper, AD102, <https://images.nvidia.com/aem-dam/Solutions/geforce/ada/nvidia-ada-gpu-architecture.pdf>). All three were accessed 2026-12-12. Other NVIDIA GPUs were not checked. An axis stays `unset` until that row's own rule sets it. A tolerance is a regression bound, not an accuracy requirement.

| Axis | Policy | Value |
|---|---|---|
| CPU fp64 reference | A host-side CPU fp64 implementation exists for every traced quantity and is the reference all GPU results are compared against. M0 is that reference for one ray and one surface. | Decided |
| fp32 candidates on GPU | Ray position, direction cosines, intersection distance t, curvature and refractive index are computed in fp32 by the M1 kernels. Whether each one stays in fp32 is still open. The parity measurement set regression tolerances only. | unset for every quantity |
| Accuracy requirement | One required accuracy per traced quantity, set by the maintainer from what downstream use needs, independently of any measured error. This is the bound that fp32 results are judged against. | unset for every quantity |
| Compensated or double-single arithmetic | Allowed only where a named test shows that a quantity's fp32 error exceeds its accuracy requirement. The test is cited where the technique is used. | unset (no use justified) |
| Error budget | One row per traced quantity, holding the measured error, the accuracy requirement, and the named test that measures it. Rows are added only by tests. | unset (no rows) |
| Tolerances | A tolerance is a regression bound on a test. It starts `unset`. The first measurement sets it, with a written rationale and the measurement artifact; the rationale explains the margin over the observed error. After that, loosening a tolerance requires the maintainer. | VAL-M0-001: 8·u·S per quantity ([VALIDATION.md](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index), artifact [`2026-12-11_523b8c2`](../artifacts/VAL-M0-001/2026-12-11_523b8c2/README.md)). VAL-M1-001: the same absolute bound on both backends, 8e-6 mm for \|t − t_ref\|, max \|P − P_ref\| and \|F(P)\|; 8e-7 mm for \|P − (P₀ + t·d)\|; 2e-7 for max \|n̂ − n̂_ref\|, max \|d′ − d′_ref\| and \|‖d′‖ − 1\|; 8e-8 for the Snell residual; 0 for \|P_x\| and \|d′_x\| ([VALIDATION.md](VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001), artifact [`2026-12-12_47a4f99`](../artifacts/VAL-M1-001/2026-12-12_47a4f99/README.md)). VAL-L1-001, VAL-L1-003 and VAL-L1-004: the VAL-M0-001 bounds, one absolute tolerance for Apple clang, GCC and MSVC. 512·u ≈ 5.684e-14 mm for the length quantities, including transferred z and transferred y; 8·u ≈ 8.882e-16 for the unit-vector quantities, including the incident direction and the transferred direction; 16·u ≈ 1.776e-15 for the Snell residual; 0 for the pupil residuals, transferred x, \|P_x\| and \|d′_x\| ([VALIDATION.md](VALIDATION.md#val-l1-001-meridional-fan-through-one-surface), artifact [`2026-12-12_213e1d0`](../artifacts/VAL-L1-001/2026-12-12_213e1d0/README.md)). VAL-L1-002 and VAL-L1-005: one absolute tolerance for both GPUs and both surfaces, 4e-6 mm for \|t − t_ref\|, max \|P − P_ref\| and \|F(P)\|; 1e-6 mm for the line residual; 4e-7 for max \|n̂ − n̂_ref\|, max \|d′ − d′_ref\| and \|‖d′‖ − 1\|; 8e-8 for the Snell residual; 0 for \|P_x\| and \|d′_x\| ([VALIDATION.md](VALIDATION.md#val-l1-002-fan-parity-for-val-l1-001), artifact [`2026-12-12_213e1d0`](../artifacts/VAL-L1-002/2026-12-12_213e1d0/README.md)). |
| Oracle precision | Closed-form expected values in the M0 test are evaluated in fp64, and their own rounding is part of the reported error. Whether a higher-precision oracle is needed is decided by the first measurement. | VAL-M0-001: fp64 is sufficient. The largest observed errors are about one ulp, 8× to 64× below the tolerances (artifact [`2026-12-11_523b8c2`](../artifacts/VAL-M0-001/2026-12-11_523b8c2/README.md)). VAL-L1-001, VAL-L1-003 and VAL-L1-004: fp64 is sufficient. The largest errors are a few ulps, 4× to 32× below the tolerances (artifact [`2026-12-12_213e1d0`](../artifacts/VAL-L1-001/2026-12-12_213e1d0/README.md)). |
| Floating-point compiler semantics | Contraction into fused multiply-add, fast-math and similar flags can change results across compilers and backends. The CPU build for M0 uses each compiler's default semantics with fast-math off, and the test prints its full compile flags. GPU compiler flags are not inherited from this rule; the M1 kernel spec sets them. A different policy needs a measurement. | unset |

No tolerance, error budget entry, or precision assignment may be written here without the named test and the artifact that produced it.
