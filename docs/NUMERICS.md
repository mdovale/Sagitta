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

### One meridional ray (M0 parameterization)

A meridional ray is a start point P₀ = (0, y₀, z₀) in mm and a direction d = (0, M, N) with M² + N² = 1. In terms of the angle-sign convention, M = sin θ and N = cos θ. Points on the ray are P(t) = P₀ + t·d. Because d is a unit vector, t is geometric path length in mm, and the optical path length of a segment in a medium of index n is n·t. Refractive indices are real, dimensionless and constant through M1. "Air" means n = 1 exactly through M1. Field and pupil are defined above but unused through M1, because M0 and M1 trace a single ray whose P₀ and d are given directly.

### Deferred

- Dispersion models are deferred to roadmap item [L2](ROADMAP.md#later).
- MTF normalization is deferred to roadmap item [L4](ROADMAP.md#later).
- The wavefront reference sphere (centre and radius) is deferred to roadmap item [L4](ROADMAP.md#later); until then, the OPD sign above is a definition with no computation behind it.
- The index sign after a reflection is deferred until a reflecting surface is introduced, which happens after M1 (multi-surface systems, [L1](ROADMAP.md#later), at the earliest).

## Precision policy

The GPU backends are expected to compute some quantities in fp32. Two assumptions behind that are to be confirmed with cited sources when M1 starts: fp64 is unavailable on Apple GPUs, and fp64 on consumer NVIDIA GPUs is slow. Each axis below is a decision that will be made by measurement. Every numeric value is `unset` until a named test measures it.

| Axis | Policy | Value |
|---|---|---|
| CPU fp64 reference | A host-side CPU fp64 implementation exists for every traced quantity and is the reference all GPU results are compared against. M0 is that reference for one ray and one surface. | Decided |
| fp32 candidates on GPU | Quantities traced through M1 that may be stored and computed in fp32 on a GPU: ray position, direction cosines, intersection distance t, curvature c, refractive index. Each one is decided separately, by the M1 parity measurement. | unset for every quantity |
| Accuracy requirement | One required accuracy per traced quantity, set by the maintainer from what downstream use needs, independently of any measured error. This is the bound that fp32 results are judged against. | unset for every quantity |
| Compensated or double-single arithmetic | Allowed only where a named test shows that a quantity's fp32 error exceeds its accuracy requirement. The test is cited where the technique is used. | unset (no use justified) |
| Error budget | One row per traced quantity, holding the measured error, the accuracy requirement, and the named test that measures it. Rows are added only by tests. | unset (no rows) |
| Tolerances | A tolerance is a regression bound on a test. It starts `unset`. The first measurement sets it, with a written rationale and the measurement artifact; the rationale explains the margin over the observed error. After that, loosening a tolerance requires the maintainer. | VAL-M0-001: set to 8·u·S per quantity ([VALIDATION.md](VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index), artifact [`2026-12-11_523b8c2`](../artifacts/VAL-M0-001/2026-12-11_523b8c2/README.md)). Every other test: unset. |
| Oracle precision | Closed-form expected values in the M0 test are evaluated in fp64, and their own rounding is part of the reported error. Whether a higher-precision oracle is needed is decided by the first measurement. | VAL-M0-001: fp64 is sufficient. The largest observed errors are about one ulp, 8× to 64× below the tolerances (artifact [`2026-12-11_523b8c2`](../artifacts/VAL-M0-001/2026-12-11_523b8c2/README.md)). |
| Floating-point compiler semantics | Contraction into fused multiply-add, fast-math and similar flags can change results across compilers and backends. The CPU build for M0 uses each compiler's default semantics with fast-math off, and the test prints its full compile flags. GPU compiler flags are not inherited from this rule; the M1 kernel spec sets them. A different policy needs a measurement. | unset |

No tolerance, error budget entry, or precision assignment may be written here without the named test and the artifact that produced it.
