# Validation

Each validation case specifies one named test: its inputs, its expected values, the error it reports, and its acceptance rule. A case is written no later than the commit that adds its test. A case is the spec of its test: if the test code and the case disagree, the test code is wrong. Changing a case's inputs or expected values counts as editing reference data and requires the maintainer. Units, coordinates and signs follow [NUMERICS.md](NUMERICS.md). Every tolerance is `unset` until a measurement sets it ([NUMERICS.md](NUMERICS.md#precision-policy)).

## Template

```
## VAL-<milestone>-<nnn>: <title>
- Status: Specified | Implemented (commit <hash>)
- Test name: <CTest name>
- Milestone: <M0 | M1 | ...>
- Purpose: <the claim this test supports, in one sentence>
- Inputs: <exact values, with units, and how each is formed in floating point>
- Expected: <closed-form expressions, or a reference artifact and its provenance-log id>
- Reported error: <quantities, metric, units, and when each applies>
- Acceptance: <what makes the test fail, stated so a reader can apply it without asking>
- Tolerance: unset | <value> — set by <measurement artifact>, rationale: <text>
- Provenance: <CLEAN_ROOM.md provenance-log id>
```

## Measurement artifact

A measurement that sets or checks a tolerance records:

- hardware;
- OS and version;
- compiler and version;
- full compile flags and build type;
- the full commit hash, measured from a clean working tree;
- the exact command;
- the unedited raw output.

Performance measurements also need the extra fields in [BENCHMARKING.md](BENCHMARKING.md#required-artifact).

## VAL-M0-001: Spherical intersection and refraction at constant index

- Status: Implemented (commit bf59292947ea8be62dcc4eeffec477d8ffe568c8060c081ef9f0484b9252c529)
- Test name: `m0_sphere_snell_analytic`
- Milestone: M0
- Purpose: the CPU fp64 reference traces one meridional ray through one spherical surface (including the plane, c = 0) between two constant-index media, and its error against closed-form values is reported.
- Provenance: PROV-0002 in [CLEAN_ROOM.md](CLEAN_ROOM.md#provenance-log). The derivation below starts from the sphere equation and Snell's law and is written out here.

### Definitions

The surface has curvature c (mm⁻¹) and its vertex at the origin. Its points satisfy

  F(P) = c(x² + y² + z²) − 2z = 0,

which for c ≠ 0 is the sphere of radius R = 1/c centred at C = (0, 0, R), and for c = 0 is the plane z = 0. Only the vertex hemisphere is part of the surface, defined by 1 − c·z > 0.

The unit surface normal, oriented toward +z at the vertex, is n̂(P) = (−c·x, −c·y, 1 − c·z) = c·(C − P) for c ≠ 0. On the surface it has unit length, because |n̂|² = 1 + c·F(P) = 1.

The ray is P(t) = P₀ + t·d, with P₀ = (x₀, y₀, z₀) and d a unit vector. Inputs are 3-vectors. Every M0 input has x₀ = 0 and L = 0. The library uses d as given and does not renormalize it.

**Intersection.** Substituting P(t) into F and using |d| = 1 gives

  c·t² − 2B·t + F(P₀) = 0,  B = N − c·(P₀·d).

For c ≠ 0 the roots are t = (B ± √(B² − c·F(P₀)))/c. For c = 0 the single root is t = F(P₀)/(2B) = −z₀/N. When c·F(P₀) is small compared with B², the root B − √(B² − c·F(P₀)) subtracts nearly equal numbers. The algebraically equal form F(P₀)/(B + √(B² − c·F(P₀))) avoids that subtraction.

The status is **hit** if some root has t > 0 and 1 − c·z(t) > 0. The hit uses the smallest such root. Otherwise the status is **miss**.

**Refraction.** Snell's law in vector form keeps the tangential component of n·d continuous across the surface. With μ = n/n′ (n on the incident side, n′ on the transmitted side) and cos I = d·n̂, it gives

  k = 1 − μ²(1 − cos²I),  d′ = μ·d + (sgn(cos I)·√k − μ·cos I)·n̂.

Here d′ is a unit vector, and d′·n̂ has the same sign as d·n̂. The sign function makes the formula valid for a ray meeting the normal from either side, with sgn(0) = +1. Every M0 sub-case has cos I > 0.

A hit with k < 0 has status **total internal reflection** (TIR) and no d′. A hit with k ≥ 0 has status **refracted**. "Hit" below means refracted or TIR.

### Closed forms used as expected values

These special cases follow from the definitions without the general quadratic.

**Axis-parallel ray** (d = (0, 0, 1)). If 1 − c²y₀² ≤ 0, the status is miss. Otherwise let s = √(1 − c²y₀²), and:

- z_s = c·y₀² / (1 + s), P = (0, y₀, z_s), t = z_s − z₀ (if t ≤ 0, the status is miss);
- n̂ = (0, −c·y₀, s), cos I = s;
- k = 1 − μ²c²y₀²; TIR if k < 0;
- d′ = (0, −c·y₀·(√k − μ·s), μ + s·(√k − μ·s)).

**Ray aimed at the centre of curvature** (c ≠ 0, |C − P₀| > |R|, d = (C − P₀)/|C − P₀|, N > 0):

- P = C − R·d, t = |C − P₀| − R;
- n̂ = d, cos I = 1, d′ = d (normal incidence leaves the direction unchanged).

**Plane** (c = 0, N > 0, z₀ < 0):

- t = −z₀/N, P = (0, y₀ + t·M, 0);
- n̂ = (0, 0, 1), cos I = N;
- k = 1 − μ²M²; TIR if k < 0; d′ = (0, μ·M, √k).

### Inputs

All sub-cases use x₀ = 0 and z₀ = −10 mm. Each decimal is the nearest fp64 value. c = 1/50 and c = −1/50 are computed as the fp64 quotients 1.0/50.0 and −1.0/50.0. In sub-case C, R = 50 and C = (0, 0, 50) are exact. There, d is computed in fp64 as v/‖v‖ with v = C − P₀ and ‖v‖ = sqrt(v_y² + v_z²). The closed forms use these same fp64 inputs. Any departure of |d| from 1 caused by rounding is part of the reported error.

| Sub-case | c (mm⁻¹) | y₀ (mm) | d | n | n′ | Expected status | Closed form |
|---|---|---|---|---|---|---|---|
| A convex | 1/50 | 10 | (0, 0, 1) | 1 | 1.5 | refracted | axis-parallel |
| B concave | −1/50 | 10 | (0, 0, 1) | 1 | 1.5 | refracted | axis-parallel |
| C centre-aimed | 1/50 | 10 | (C − P₀)/‖C − P₀‖ | 1 | 1.5 | refracted | centre-aimed |
| D plane | 0 | 10 | (0, 0.6, 0.8) | 1 | 1.5 | refracted | plane |
| E TIR | 1/50 | 40 | (0, 0, 1) | 1.5 | 1 | TIR | axis-parallel |
| F miss | 1/50 | 60 | (0, 0, 1) | 1 | 1.5 | miss | axis-parallel |
| G small curvature | 1e-8 | 10 | (0, 0, 1) | 1 | 1.5 | refracted | axis-parallel |

No sub-case is near a status boundary. Wherever they apply, the boundary quantities 1 − c²y₀² and k are at least 0.3 away from zero. Sub-case G exposes the cancellation described under Intersection. Sub-case D exposes division by c.

### Reported error

The test prints a header with the compiler, its version, the build type, and the full compile flags passed in by the build. Then, for each sub-case, it prints:

- the expected and returned status;
- when both statuses are hit: |t − t_exp| (mm), max over components of |P − P_exp| (mm), max over components of |n̂ − n̂_exp|, |F(P)| (mm), ‖P − (P₀ + t·d)‖ (Euclidean norm, mm), and |P_x| (mm);
- when both statuses are refracted: max over components of |d′ − d′_exp|, | ‖d′‖ − 1 |, |n·‖d × n̂‖ − n′·‖d′ × n̂‖|, and |d′_x|.

A quantity outside its condition is not printed.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. a sub-case is missing from the output;
2. a returned status differs from the expected status;
3. a printed error or residual is not finite (NaN or infinity);
4. a printed error or residual exceeds its tolerance (below).

The test passes when it runs, prints every applicable quantity for all seven sub-cases, and exits 0. The M0 exit criterion ([ROADMAP.md](ROADMAP.md#m0)) was met at commit `bf59292`, while the tolerance was still `unset` and condition 4 did not apply. The first measurement then set the tolerances below.

- Tolerance: set by the measurement artifact [`artifacts/VAL-M0-001/2026-12-11_523b8c2`](../artifacts/VAL-M0-001/2026-12-11_523b8c2/README.md) (Apple clang 21.0.0 and GCC 14.4.0 on an Apple M5 Ultra), and accepted by the maintainer on 2026-12-11. Each quantity has one absolute tolerance for every sub-case, 8·u·S, where u = 2⁻⁵³ is the fp64 unit roundoff and S bounds the quantity's magnitude. Loosening a tolerance requires the maintainer.

| Quantity | S | Tolerance | Observed max (sub-case) |
|---|---|---|---|
| \|t − t_exp\|, max \|P − P_exp\| | 64 mm | 512·u ≈ 5.684e-14 mm | 3.553e-15 mm (E) |
| \|F(P)\| | 64 mm | 512·u ≈ 5.684e-14 mm | 2.525e-15 mm (G) |
| ‖P − (P₀ + t·d)‖ | 64 mm | 512·u ≈ 5.684e-14 mm | 0 |
| max \|n̂ − n̂_exp\|, max \|d′ − d′_exp\| | 1 | 8·u ≈ 8.882e-16 | 1.110e-16 (E, D) |
| \| ‖d′‖ − 1 \| | 1 | 8·u ≈ 8.882e-16 | 0 |
| \|n·‖d × n̂‖ − n′·‖d′ × n̂‖\| | 2 | 16·u ≈ 1.776e-15 | 2.776e-17 (A, B) |
| \|P_x\|, \|d′_x\| | — | 0 | 0 |

Rationale:

- **Scale S.** Every M0 length is below 64 mm: \|t\| ≤ 30 mm and every \|P\| component ≤ 40 mm. Unit vectors have S = 1. The Snell terms carry an index of at most 1.5, so S = 2.
- **Margin over the observed error.** The largest observed errors are about one ulp of their quantity; for example, 3.553e-15 mm is one ulp at t ≈ 30 mm. Both the library and the fp64 oracle round, and contraction into fused multiply-add may differ between compilers. A bound of 8 ulp at the top of each range covers that with a margin of 8× to 64× over the observed maxima.
- **Still catches cancellation.** With the subtracting root (B − √(B² − c·F(P₀)))/c instead of the cancellation-free form, sub-case G has \|t − t_exp\| ≈ 5.4e-9 mm with both compilers, about 10⁵ times the tolerance.
- **Zeros by rounding.** The line residual and \| ‖d′‖ − 1 \| measured 0, but that is not guaranteed. The test and the library evaluate P₀ + t·d with the same expression, and the norm rounds. Both get the ordinary tolerance for their scale.
- **Exact zeros.** \|P_x\| and \|d′_x\| have tolerance 0. Every x input is +0, and each x component is formed only from products with a zero factor and sums of zeros (P_x = 0 + t·0, n̂_x = −c·0, d′_x = μ·0 + g·n̂_x). In IEEE 754 arithmetic these are exactly ±0 for finite operands, with or without fused multiply-add, so a nonzero value is a defect, not rounding.
- These are regression bounds. They are not the accuracy requirements in [NUMERICS.md](NUMERICS.md#precision-policy), which the maintainer sets independently.

## VAL-M1-001: Cross-backend parity for VAL-M0-001

- Status: Implemented (commit 47a4f99fa9123dc8ed7359c538e2d7c8f1e0ed1f5ff3f235c606bcbb08c49d34)
- Test names: `m1_sphere_snell_parity_metal` (on the Apple machine) and `m1_sphere_snell_parity_cuda` (on the NVIDIA machine), run from the same commit.
- Kernel spec: [trace_sphere](kernels/trace_sphere.md)
- Milestone: M1
- Purpose: the Metal and CUDA implementations of the VAL-M0-001 trace, computing in fp32, are compared with the CPU fp64 reference, and the error is reported per backend.
- Inputs: the seven VAL-M0-001 sub-cases.
- Expected: the CPU fp64 reference outputs for the same sub-cases.
- Reported error: per backend and per sub-case, the VAL-M0-001 quantities measured against the reference.
- Acceptance: each test fails on a missing sub-case, a status mismatch, a non-finite value, or a printed error above its tolerance. The sub-cases are far from status boundaries, so a mismatch is a defect.
- Fixed in the kernel spec written with M1:
  - how inputs are rounded to fp32;
  - whether residuals are evaluated on the device or on the host;
  - whether the trace is one kernel or two (VAL-M1-001 is the parity test for every kernel M1 introduces);
  - the GPU compilers' floating-point flags.
- Tolerance: set from the measurement artifact [`artifacts/VAL-M1-001/2026-12-12_47a4f99`](../artifacts/VAL-M1-001/2026-12-12_47a4f99/README.md) (metal 32023.922 on an Apple M5 Ultra, and nvcc 13.5.37 on an RTX 4090), and accepted by the maintainer on 2026-12-12. One absolute tolerance per quantity, the same for both backends and every sub-case. Loosening a tolerance requires the maintainer.

| Quantity | Tolerance | Observed max (sub-case) |
|---|---|---|
| \|t − t_ref\|, max \|P − P_ref\|, \|F(P)\| | 8e-6 mm | 3.815e-6 mm (E) |
| \|P − (P₀ + t·d)\| | 8e-7 mm | 3.077e-7 mm (C) |
| max \|n̂ − n̂_ref\|, max \|d′ − d′_ref\|, \|‖d′‖ − 1\| | 2e-7 | 8.345e-8 (E) |
| \|n·‖d × n̂‖ − n′·‖d′ × n̂‖\| | 8e-8 | 2.980e-8 (D) |
| \|P_x\|, \|d′_x\| | 0 | 0 |

Rationale:

- **One bound for both backends.** The Metal and CUDA results agreed to the last printed digit, except three residuals that differed by one unit in the last place. The observed maximum in the table is the greater of the two.
- **Margin.** Each bound is twice the larger observed maximum, rounded up to one significant figure. The position error is about four fp32 ulps of a 10 mm quantity. The bound includes rounding the inputs to fp32; the reference is evaluated on the original fp64 inputs.
- **Exact zeros.** \|P_x\| and \|d′_x\| stay at 0 for the same reason as in VAL-M0-001, and both backends printed 0.
- These are regression bounds for these seven sub-cases. They are not the accuracy requirements in [NUMERICS.md](NUMERICS.md#precision-policy).

## VAL-L1-001: Meridional fan through one surface

- Status: Implemented
- Test name: `l1_meridional_fan_analytic`
- Milestone: L1
- Purpose: a meridional fan from an object at infinity, through one spherical surface, is built from a field angle and pupil coordinates and traced by the CPU fp64 reference.
- Provenance: PROV-0012 for the ray. The trace algebra is PROV-0002. The axis-parallel closed forms are VAL-M0-001.

### Ray

The object is at infinity. The field angle θ is in degrees, measured from +z and positive toward +y. The entrance pupil is an input: a disk of radius ρ in the plane z = z_p, centred on the axis. It is not a pupil solved from a stop. A sample has normalized coordinate Py and Px = 0. The ray passes through

  P₀ = (0, Py·ρ, z_p)

with direction

  d = (0, sin θ, cos θ),

where θ is the field angle converted to radians. The direction is not renormalized. Finite objects are not in this test. There is one surface, the VAL-M0-001 surface, traced by `intersect_sphere` and `refract`.

### Inputs

Each decimal is the nearest fp64 value. c = 1/50 is the fp64 quotient 1.0/50.0. For sample C, M = 1/2 exactly and N = √3/2, computed as `sqrt(3)/2`. Samples A and B are one fan: the same field, radius and pupil plane. C and D are separate fans because the field or the radius differs.

| Sample | θ (deg) | ρ (mm) | z_p (mm) | Py | c (mm⁻¹) | n | n′ | Expected status | Trace oracle |
|---|---|---|---|---|---|---|---|---|---|
| A chief | 0 | 10 | −10 | 0 | 1/50 | 1 | 1.5 | refracted | VAL-M0-001 axis-parallel, y₀ = 0 |
| B height | 0 | 10 | −10 | 1 | 1/50 | 1 | 1.5 | refracted | VAL-M0-001 axis-parallel, y₀ = 10, the sub-case A ray |
| C field | 30 | 20 | −10 | 0.5 | 1/50 | 1 | 1.5 | refracted | `intersect_sphere` and `refract` on the closed-form ray above, not on the library's ray |
| D miss | 0 | 60 | −10 | 1 | 1/50 | 1 | 1.5 | miss | VAL-M0-001 axis-parallel, y₀ = 60, the sub-case F ray |

### Reported error

The test prints the compiler, the build type, and the compile commands recorded for the reference sources and for this test. Then, for each sample:

- the expected and returned status;
- |P₀_x|, |P₀_y − Py·ρ|, |P₀_z − z_p|, max over components of |d − d_exp|, and ||d| − 1|;
- when both statuses are hit: the VAL-M0-001 trace quantities, against that sample's oracle;
- when both statuses are refracted: the VAL-M0-001 refraction quantities, against that sample's oracle.

A quantity outside its condition is not printed.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. a sample is missing from the output;
2. a returned status differs from the expected status, or the oracle's status differs from the expected status;
3. a printed value is not finite;
4. a printed error or residual exceeds its tolerance (below).

The test passes when it runs, prints every applicable quantity for all four samples, and exits 0.

- Tolerance: set from the measurement artifact [`artifacts/VAL-L1-001/2026-12-12_213e1d0`](../artifacts/VAL-L1-001/2026-12-12_213e1d0/README.md) (Apple clang 21.0.0 and GCC 14.4.0 on an Apple M5 Ultra, and MSVC 19.52 on Windows 11), and accepted by the maintainer on 2026-12-12. VAL-L1-003 and VAL-L1-004 use these same absolute tolerances. One value per quantity, for every sample and for all three compilers. Loosening a tolerance requires the maintainer.

| Quantity | Tolerance | Observed max |
|---|---|---|
| \|t − t_exp\|, \|F(P)\| | 512·u ≈ 5.684e-14 mm | 3.553e-15 mm (C and A) |
| max \|P − P_exp\| | 512·u ≈ 5.684e-14 mm | 1.776e-15 mm (A) |
| \|P − (P₀ + t·d)\| | 512·u ≈ 5.684e-14 mm | 0 |
| max \|d − d_exp\| | 8·u ≈ 8.882e-16 | 1.110e-16 (C) |
| \|‖d‖ − 1\|, max \|n̂ − n̂_exp\| | 8·u ≈ 8.882e-16 | 0 |
| max \|d′ − d′_exp\|, \|‖d′‖ − 1\| | 8·u ≈ 8.882e-16 | 2.220e-16 (VAL-L1-003 plane, MSVC) |
| Snell residual | 16·u ≈ 1.776e-15 | 1.110e-16 (C) |
| \|P₀_x\|, \|P₀_y − Py·ρ\|, \|P₀_z − z_p\|, \|P_x\|, \|d′_x\| | 0 | 0 |

u = 2⁻⁵³. The length tolerance is the VAL-M0-001 length tolerance: the traced lengths in these errors stay inside that scale, S = 64 mm.

Rationale:

- **One bound for three cases and three compilers.** Apple clang and GCC agree on the result lines of VAL-L1-001, VAL-L1-003 and VAL-L1-004. MSVC differs by at most one ulp. The observed maximum in the table is the greater of the three cases and the three compilers.
- **Margin.** 3.553e-15 mm is 16× below 512·u. 1.776e-15 mm is 32× below it. The MSVC plane direction, 2.220e-16, is 4× below 8·u. The 30° direction error, 1.110e-16, is 8× below 8·u. The Snell residual, 1.110e-16, is 16× below 16·u.
- **Exact zeros.** On these samples the pupil products are exact fp64 values, and z_p is copied. \|P_x\| and \|d′_x\| are structural zeros, as in VAL-M0-001. A nonzero value is a defect.
- **Zeros by rounding.** \|P − (P₀ + t·d)\| and \|‖d‖ − 1\| measured 0. Each keeps the ordinary tolerance for its scale, as in VAL-M0-001.
- **Sample C.** The trace comparison on the 30° ray uses `intersect_sphere` and `refract` on the closed-form ray. It does not catch a bug shared with the reference. The check of the direction against (0, 1/2, √3/2) is independent of that trace.
- These are regression bounds. They are not the accuracy requirements in [NUMERICS.md](NUMERICS.md#precision-policy), which stay unset.

## VAL-L1-002: Fan parity for VAL-L1-001

- Status: Implemented
- Test names: `l1_meridional_fan_parity_metal` (on the Apple machine) and `l1_meridional_fan_parity_cuda` (on the NVIDIA machine), run from the same commit.
- Milestone: L1
- Purpose: the four VAL-L1-001 samples, traced in fp32 by `trace_sphere`, are compared with the CPU fp64 fan.
- Kernel spec: [trace_sphere](kernels/trace_sphere.md). This case adds no kernel. Each sample is one launch of the existing kernel.
- Inputs: the four VAL-L1-001 samples. `trace_meridional_ray` builds the ray in fp64 from the original fan inputs. The launch receives that ray and rounds each of curvature, origin, direction, n and n′ with `round_to_fp32`. The direction is not renormalized after the cast.
- Expected: the CPU fan's status, t, P, n̂ and d′ for the same sample.
- Reported error: the VAL-M1-001 quantities, per sample, against the CPU fan. Residuals are evaluated on the host in fp64 from the fp32 inputs promoted back and the GPU outputs.
- Acceptance: each test fails on a missing sample, a status mismatch, a non-finite printed value, or a printed error above its tolerance.
- Tolerance: set from the measurement artifact [`artifacts/VAL-L1-002/2026-12-12_213e1d0`](../artifacts/VAL-L1-002/2026-12-12_213e1d0/README.md) (metal 32023.922 on an Apple M5 Ultra, and nvcc 13.5.37 on an RTX 4090), and accepted by the maintainer on 2026-12-12. VAL-L1-005 uses these same absolute tolerances, on both surfaces. One value per quantity, for both backends and every sample. Loosening a tolerance requires the maintainer. No batch of rays is launched.

| Quantity | Tolerance | Observed max |
|---|---|---|
| \|t − t_ref\|, max \|P − P_ref\|, \|F(P)\| | 4e-6 mm | 1.580e-6 mm (B, \|F(P)\|) |
| \|P − (P₀ + t·d)\| | 1e-6 mm | 4.772e-7 mm (C) |
| max \|n̂ − n̂_ref\|, max \|d′ − d′_ref\|, \|‖d′‖ − 1\| | 4e-7 | 1.522e-7 (VAL-L1-005 plane, B) |
| Snell residual | 8e-8 | 2.201e-8 (C) |
| \|P_x\|, \|d′_x\| | 0 | 0 |

Rationale:

- **One bound for both cases, both backends and both surfaces.** Metal and CUDA differ in the last printed digit, or by one fp64 ulp on the chief ray. The observed maximum in the table is the greater of the two backends and of VAL-L1-002 and VAL-L1-005.
- **Margin.** Each bound is at least twice the largest observed error in its group, taken as the next value among 1, 2, 4 and 8 times a power of ten. That rounding is the one that fixes the VAL-M1-001 bounds. \|F(P)\| is 1.580e-6 mm, so the position bound is 4e-6 mm (2.53×). max \|P − P_ref\| is 8.534e-7 mm (4.69×) and \|t − t_ref\| is 8.292e-7 mm (4.82×). The line residual is 4.772e-7 mm, so its bound is 1e-6 mm (2.10×). The plane's max \|d′ − d′_ref\| in VAL-L1-005 is 1.522e-7, and \|‖d′‖ − 1\| there is 1.502e-7, so the direction bound is 4e-7 (2.63× and 2.66×). max \|n̂ − n̂_ref\| is 3.566e-8 (11.2× below that bound). The Snell residual is 2.201e-8, so its bound is 8e-8 (3.63×).
- **Exact zeros.** \|P_x\| and \|d′_x\| stay at 0, as in VAL-M1-001, and both backends printed 0.
- These are regression bounds for these samples. They are not the accuracy requirements in [NUMERICS.md](NUMERICS.md#precision-policy), which stay unset.

## VAL-L1-003: One ray through two surfaces

- Status: Implemented
- Test name: `l1_two_surface_ray_analytic`
- Milestone: L1
- Purpose: one meridional ray from an object at infinity is traced by the CPU fp64 reference through two surfaces, and the transfer between them is checked against closed forms.
- Provenance: PROV-0013. The ray is PROV-0012. Each surface is PROV-0002. The axis-parallel and plane closed forms are VAL-M0-001.

### Transfer

The pupil is an input. Surface 1 has its vertex at the origin of the ray's frame, and the ray is traced by `intersect_sphere` and `refract`.

The thickness τ is positive when surface 2's vertex lies at +z from surface 1's vertex ([NUMERICS.md](NUMERICS.md)). There is no tilt and no decenter. Surface 2 has its own local frame, origin at its vertex. After a refraction at surface 1, the ray in that frame is

  P₀₂ = P − (0, 0, τ),  d₂ = d′,

where P and d′ are the surface-1 hit and the refracted direction. d₂ is not renormalized. Surface 2 is then `intersect_sphere` and, on a hit, `refract` from n′ to n″.

If surface 1 misses or is total internal reflection, surface 2 is not traced. The transferred origin and direction, and the surface-2 distance, point, normal and direction, are NaN. Those surface-2 statuses are unused. On a miss at surface 2, refraction there is not computed: its direction is NaN and its status is unused.

### Inputs

Each decimal is the nearest fp64 value. c = 1/50 is the fp64 quotient 1.0/50.0. Every sample has θ = 0, z_p = −10 mm and Py = 1, so the incident ray is axis-parallel with y₀ = ρ. Surface 2 is the plane c₂ = 0. n = 1, n′ = 1.5 and n″ = 1.

| Sample | ρ (mm) | τ (mm) | Surface 1 | Surface 2 | Trace oracle |
|---|---|---|---|---|---|
| A height | 10 | 10 | refracted | refracted | axis-parallel, then the plane on the transferred closed-form ray |
| B short | 10 | 0.5 | refracted | miss | the same, with τ = 0.5 |
| C miss | 60 | 10 | miss | not traced | VAL-M0-001 axis-parallel, y₀ = 60, the sub-case F ray |

Sample A is the VAL-L1-001 height ray, which is the VAL-M0-001 sub-case A ray. Its sag is z_s = c·y₀² / (1 + √(1 − c²y₀²)) = 2 / (1 + √0.96), which is less than 2 mm, so τ = 10 mm places the plane after the hit. Sample B uses the same ray with τ = 0.5 mm. That sag is greater than 1 mm, so the transferred origin has z > 0 and the forward plane hit does not exist. Sample C misses surface 1, so surface 2 is not traced.

### Reported error

The test prints the compiler, the build type, and the compile commands recorded for the reference sources and for this test. Then, for each sample:

- the expected and returned status of surface 1;
- |P₀_x|, |P₀_y − Py·ρ|, |P₀_z − z_p|, max over components of |d − d_exp|, and ||d| − 1|, with d_exp = (0, 0, 1);
- when both surface-1 statuses are hit: the VAL-M0-001 trace quantities, against the axis-parallel closed form;
- when both are refracted: the VAL-M0-001 refraction quantities, against that closed form;
- when surface 2 is not traced: that each component of the transferred origin and direction, and of the surface-2 distance, point, normal and direction, is NaN;
- otherwise: the expected and returned status of surface 2; |transferred x − P_x|, |transferred y − P_y| and |transferred z − (P_z − τ)| against the closed-form hit; max over components of |transferred d − d′| against the closed-form refracted direction;
- when both surface-2 statuses are hit: the VAL-M0-001 trace and refraction quantities, against the plane closed form on that transferred closed-form ray;
- when both surface-2 statuses are miss: that the surface-2 distance, point, normal and direction are NaN.

A quantity outside its condition is not printed. The Snell residual is |n·‖d × n̂‖ − n′·‖d′ × n̂‖| at that surface.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. a sample is missing from the output;
2. a returned status differs from the expected status, or the oracle's status differs from the expected status;
3. a printed value that the case requires to be finite is not finite;
4. a component that the case requires to be NaN is not NaN;
5. a printed error or residual exceeds its tolerance (below).

The test passes when it runs, prints every applicable quantity for all three samples, and exits 0.

- Tolerance: the [VAL-L1-001](#val-l1-001-meridional-fan-through-one-surface) tolerances for every quantity that case names. The transfer quantities below are set from the measurement artifact [`artifacts/VAL-L1-003/2026-12-12_213e1d0`](../artifacts/VAL-L1-003/2026-12-12_213e1d0/README.md), accepted by the maintainer on 2026-12-12. VAL-L1-004 uses this table too. Loosening a tolerance requires the maintainer.

| Quantity | Tolerance | Observed max |
|---|---|---|
| \|transferred x − P_x\| | 0 | 0 |
| \|transferred y − P_y\| | 512·u ≈ 5.684e-14 mm | 0 |
| \|transferred z − (P_z − τ)\| | 512·u ≈ 5.684e-14 mm | 1.776e-15 mm (VAL-L1-004) |
| max \|transferred d − d′\| | 8·u ≈ 8.882e-16 | 2.776e-17 (VAL-L1-004 C) |

Rationale:

- **Transferred x** is the structural zero \|P_x\|, copied. A nonzero value is a defect.
- **Transferred y** measured 0. It is a copy compared with the closed form, so it keeps the length tolerance.
- **Transferred z** reaches 1.776e-15 mm, 32× below the length tolerance.
- **Transferred direction** reaches 2.776e-17, 32× below 8·u.

## VAL-L1-004: Meridional fan through two surfaces

- Status: Implemented (commit bff1cf606d5c5b692e69e70bbe84693ed4528e48554dd0ca7ccf7beb644724ed)
- Test name: `l1_two_surface_fan_analytic`
- Milestone: L1
- Purpose: the VAL-L1-001 meridional fan is traced by the CPU fp64 reference through the two surfaces of VAL-L1-003, and the error against closed forms is reported.
- Provenance: PROV-0014. The ray is PROV-0012. The transfer is PROV-0013. Each surface is PROV-0002.

### Inputs

The four samples are the VAL-L1-001 samples. Every sample uses the VAL-L1-003 surfaces: c = 1/50, n = 1, n′ = 1.5, thickness τ = 10 mm, c₂ = 0 and n″ = 1. Decimals and the curvature quotient are formed as in VAL-L1-001. Samples A and B are one fan. C and D are separate fans because the field or the radius differs. The pupil stays an input. The transfer is the VAL-L1-003 transfer.

| Sample | Surface 1 | Surface 2 | Trace oracle |
|---|---|---|---|
| A chief | refracted | refracted | VAL-M0-001 axis-parallel, y₀ = 0, then the plane on that closed-form ray |
| B height | refracted | refracted | VAL-M0-001 axis-parallel, y₀ = 10, then the plane. This is VAL-L1-003 sample A |
| C field | refracted | refracted | `intersect_sphere` and `refract` on the VAL-L1-001 closed-form ray, then the plane on that oracle's transferred ray, not on the library fan's ray |
| D miss | miss | not traced | VAL-M0-001 axis-parallel, y₀ = 60 |

### Reported error

The test prints the compiler, the build type, and the compile commands recorded for the reference sources and for this test. Then, for each sample, it prints the VAL-L1-003 quantities. d_exp is (0, 0, 1) for A, B and D, and (0, 1/2, √3/2) for C, with √3/2 computed as `sqrt(3)/2`.

The test also traces A and B as one fan and compares that fan with the single-ray calls. It fails if those calls disagree on the incident origin's y or on the transferred origin's y.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. a sample is missing from the output;
2. a returned status differs from the expected status, or the oracle's status differs from the expected status;
3. a printed value that the case requires to be finite is not finite;
4. a component that the case requires to be NaN is not NaN;
5. the one fan of samples A and B disagrees with the single-ray calls on either y above;
6. a printed error or residual exceeds its tolerance.

The test passes when it runs, prints every applicable quantity for all four samples, and exits 0. The fan-versus-single-ray check on y stays exact. It prints no error, and it has no numeric tolerance.

- Tolerance: the [VAL-L1-001](#val-l1-001-meridional-fan-through-one-surface) tolerances, and the [VAL-L1-003](#val-l1-003-one-ray-through-two-surfaces) transfer tolerances. Set from the measurement artifact [`artifacts/VAL-L1-004/2026-12-12_213e1d0`](../artifacts/VAL-L1-004/2026-12-12_213e1d0/README.md), accepted by the maintainer on 2026-12-12. This case's largest length error is 3.553e-15 mm, sample C at surface 1. Its largest direction error is the MSVC plane value cited in VAL-L1-001. Loosening a tolerance requires the maintainer.

## VAL-L1-005: Fan parity for VAL-L1-004

- Status: Implemented (commit 4e5f7726471ddb1da46457c7d2ed3a0e8d93f0344c69dc8fa3af92c0fbd92fdb)
- Test names: `l1_two_surface_fan_parity_metal` (on the Apple machine) and `l1_two_surface_fan_parity_cuda` (on the NVIDIA machine), run from the same commit.
- Milestone: L1
- Purpose: the VAL-L1-004 fan, traced in fp32 by `trace_sphere`, is compared with the CPU fp64 two-surface fan.
- Kernel spec: [trace_sphere](kernels/trace_sphere.md). This case adds no kernel. Surface 1 is one launch on the CPU fan's ray. When the reference status at surface 1 is refracted and the GPU status matches, the host forms the next ray from the GPU outputs,

  P₀₂ = P − (0, 0, τ),  d₂ = d′,

  and launches `trace_sphere` for surface 2. d₂ is not renormalized. When surface 1 is not refracted, surface 2 is not launched.
- Inputs: the four VAL-L1-004 samples, including τ = 10 mm, c₂ = 0 and n″ = 1. Each launch rounds curvature, origin, direction and the two indices with `round_to_fp32`. The second launch rounds the transferred GPU ray, not the CPU fan's transferred ray.
- Expected: the CPU fan's status, t, P, n̂ and d′ at each launched surface.
- Reported error: the VAL-M1-001 quantities, per surface, against the CPU fan. Residuals are evaluated on the host in fp64 from the fp32 inputs of that launch promoted back and the GPU outputs. The Snell residual is |n·‖d × n̂‖ − n′·‖d′ × n̂‖| at that surface.
- Acceptance: each test fails on a missing sample, a status mismatch, a non-finite printed value, or a printed error above its tolerance.
- Tolerance: the [VAL-L1-002](#val-l1-002-fan-parity-for-val-l1-001) tolerances, for each launched surface. Set from the measurement artifact [`artifacts/VAL-L1-005/2026-12-12_213e1d0`](../artifacts/VAL-L1-005/2026-12-12_213e1d0/README.md), accepted by the maintainer on 2026-12-12. On the plane, max \|d′ − d′_ref\| is 1.522e-7 and \|F(P)\| is 6.577e-7 mm. Loosening a tolerance requires the maintainer. No batch of rays is launched.
- Provenance: PROV-0010, PROV-0011, PROV-0013 and PROV-0014.

## VAL-L2-001: Fused silica Sellmeier index

- Status: Implemented
- Test name: `l2_fused_silica_sellmeier_analytic`
- Milestone: L2
- Purpose: the CPU fp64 host function returns the real refractive index of fused silica at the Malitson condition, and the absolute difference from an independent evaluation of formula 1 is reported.
- Provenance: PROV-0015, PROV-0016 and PROV-0017 in [CLEAN_ROOM.md](CLEAN_ROOM.md#provenance-log).

### Formula

Wavelength λ is in micrometres. Formula 1, "Sellmeier (preferred)", from PROV-0015, with the seven coefficients of PROV-0016 in file order:

n² − 1 = C1 + C2 λ² / (λ² − C3²) + C4 λ² / (λ² − C5²) + C6 λ² / (λ² − C7²)

n = +√(n²)

C1 = 0, C2 = 0.6961663, C3 = 0.0684043, C4 = 0.4079426, C5 = 0.1162414, C6 = 0.8974794, C7 = 9.896161.

Each decimal stored or passed as an input is the nearest fp64 value of that decimal text. There is no eighth coefficient. Temperature is not an argument. The condition is temperature 293, comment "Fused silica, 20 °C". The host function is not a GPU kernel. It does not call `intersect_sphere`, `refract`, the fan, or the transfer.

The data file lists the range ends and does not say whether they are included. This case includes them. For a finite wavelength, `evaluated` means 0.21 ≤ λ ≤ 6.7. `out_of_range` means λ < 0.21 or λ > 6.7. A non-finite wavelength is `out_of_range`. On `out_of_range`, n is NaN. On `evaluated`, n is finite and greater than 0.

### Inputs

The in-range inputs are the decimals 0.21, 1, and 6.7. The out-of-range inputs are the decimals 0.2 and 6.8, and one quiet NaN.

### Expected

`n_formula` is the test executable's own fp64 evaluation of the formula above at that wavelength. The test does not obtain `n_formula` by calling `fused_silica_malitson`. The in-range status is `evaluated`. The out-of-range status is `out_of_range`, and n is NaN.

### Reported error

The test prints:

- a header `VAL-L2-001 l2_fused_silica_sellmeier_analytic`;
- the compiler id and version, the build type, and the compile command, in the same role as the header of `l1_two_surface_fan_analytic`;
- for each in-range input: the wavelength decimal, status `evaluated`, n, n_formula, and `|n - n_formula|` followed by the text `(tolerance to be set by measurement)`. n and n_formula are printed with 17 significant digits;
- for 0.2, 6.8, and the quiet NaN: the wavelength, status `out_of_range`, and `n nan`;
- a final line `result: pass, 0 failure(s)` or `result: FAIL, <N> failure(s)`.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. any listed input is missing from the output;
2. a status differs from the status required above;
3. an in-range n is not finite;
4. an in-range n is not greater than 0;
5. an in-range `|n - n_formula|` is not finite;
6. an out-of-range n is not NaN.

While the regression bound remains the words "to be set by measurement", the size of a finite `|n - n_formula|` does not exit non-zero. The test passes when it prints every listed input and exits 0.

A misreading of formula 1 copied into both the library and this test makes the difference zero and is not caught. This case adds no tabulated index.

- Tolerance: `|n - n_formula|`, dimensionless, is "to be set by measurement". The comparison is the absolute difference between `fused_silica_malitson` and the test's own fp64 evaluation of formula 1 at that wavelength. The accuracy requirement stays unset. Status, the sign of n, and a NaN result are acceptance conditions, not tolerances. This case writes no numeric tolerance.

## Probe: l3_sphere_dt_dc_experiment

This section is not a validation case. It is not VAL-L3-001.

- Status: Implemented
- Test name: `l3_sphere_dt_dc_experiment`
- Milestone: L3
- Purpose: one hand-derived reverse-mode partial of intersection distance with respect to curvature is compared with three central quotients of `intersect_sphere` on VAL-M0-001 sub-case A.
- Provenance: PROV-0018 in [CLEAN_ROOM.md](CLEAN_ROOM.md#provenance-log). The algebra is PROV-0002.

### Sample

VAL-M0-001 sub-case A and no other sample. Curvature is the fp64 quotient `1.0/50.0`. The origin is `(0, 10, -10)` mm, each decimal the nearest fp64 value. The direction is `(0, 0, 1)` and is not renormalized. Indices are not inputs.

### Derivative

The adjoint is `intersect_sphere_dt_dc`. It is the reverse-mode adjoint of the root `intersect_sphere` selects. The incoming seed on `t` is 1. The incoming seeds on the intersection point and the normal are 0. The sweep uses the intermediates `intersect_sphere` computes: F(P₀), B, the discriminant, its square root, q, and the selected root. On this sample that root is F(P₀)/q. The comparisons that select it are locally constant, so the sweep differentiates the selected expression. On a miss the partial is a quiet NaN. This sample is a hit.

For `k` in {8, 12, 16}, `h = c · 2^(−k)` with `2^(−k) = std::ldexp(1.0, -k)`, and `q_k = (t(c+h) − t(c−h)) / (2h)`. Both perturbed distances come from `intersect_sphere` with the same origin and direction. The quotient does not call the adjoint.

### Reported output

The test prints:

- a header `l3_sphere_dt_dc_experiment`;
- the compiler id and version, the build type, and the compile command, in the same role as the header of `l2_fused_silica_sellmeier_analytic`;
- one line `dt_dc <dt_dc>` with `%.17g`;
- for each k in 8, 12, and 16, one line `k <k> h <h> q_k <q_k> |dt_dc - q_k| <abs>`, with `h`, `q_k`, and the absolute difference printed with `%.17g`;
- a final line `result: pass, 0 failure(s)` or `result: FAIL, <N> failure(s)`.

### Acceptance

The acceptance is the kill criterion. The test exits non-zero if any of the following is true:

1. the adjoint call does not return hit, or `dt_dc` is not finite, or `dt_dc` is not greater than 0;
2. for any of the three steps, either `intersect_sphere` call is not a hit, either perturbed `t` is not finite, `q_k` is not finite, `q_k` is not greater than 0, or `|dt_dc - q_k|` is not finite;
3. `|dt_dc - q_12| < |dt_dc - q_8|` is false, or `|dt_dc - q_16| < |dt_dc - q_12|` is false;
4. a required sample line is missing from the output. The required lines are the `dt_dc` line and the three `k` lines.

The strict decrease across k = 8, 12, and 16 is an acceptance condition, not a tolerance. This section writes no numeric tolerance.

## VAL-L3-001: Partial of intersection distance with respect to curvature

- Status: Implemented
- Test name: `l3_sphere_dt_dc_analytic`
- Milestone: L3
- Purpose: the CPU fp64 host function returns the partial of intersection distance with respect to curvature on one ray, and the absolute differences from an independent derivative and from a central quotient are reported.
- Provenance: PROV-0018 and PROV-0019 in [CLEAN_ROOM.md](CLEAN_ROOM.md#provenance-log). The intersection algebra is PROV-0002. [ADR-0003](adr/0003-hand-derived-adjoint.md) is the decision.

### Sample

VAL-M0-001 sub-case A and no other sample. Curvature is the fp64 quotient `1.0/50.0`. The origin is `(0, 10, -10)` mm, each decimal the nearest fp64 value. The direction is `(0, 0, 1)` and is not renormalized. `x₀` is 0. Indices are not inputs. Sub-case A is a hit. This case does not evaluate a miss, total internal reflection, aperture clipping, or vignetting.

### Derivative

`intersect_sphere_dt_dc` is the reverse-mode adjoint of the root `intersect_sphere` selects. The incoming seed on `t` is 1. The incoming seeds on the intersection point and the normal are 0. The sweep uses F(P₀), B, the discriminant, its square root, q, and the selected root. On this sample that root is F(P₀)/q. The comparisons that select it are locally constant, so the sweep differentiates the selected expression. The host function is CPU fp64. It is not a GPU kernel. It does not call `refract`, the fan, the transfer, or `fused_silica_malitson`.

The closed form differentiated by this test, and not by the library, is the VAL-M0-001 axis-parallel form with this direction. `s = √(1 − c² y₀²)`, `z_s = c y₀² / (1 + s)`, and `t = z_s − z₀`, with `z₀` independent of `c`. The test's own derivative is `dt_formula = y₀² / (s (1 + s))`, evaluated in fp64 from those inputs. The test does not obtain `dt_formula` by calling `intersect_sphere_dt_dc`.

`dt_diff` is the central quotient `(t(c+h) − t(c−h)) / (2h)` at `k = 16`, where `h = c · 2^(−16)` and `2^(−16)` is `std::ldexp(1.0, -16)`. Both perturbed distances come from `intersect_sphere` with the same origin and direction. The quotient does not call the adjoint.

The printed `t` is the distance `intersect_sphere` returns for the unperturbed sample.

### Reported error

The test prints:

- a header `VAL-L3-001 l3_sphere_dt_dc_analytic`;
- the compiler id and version, the build type, and the compile command, in the same role as the header of `l2_fused_silica_sellmeier_analytic`;
- one sample line `sample A status hit t <t> dt_dc <dt_dc> dt_formula <dt_formula> dt_diff <dt_diff>`, each value with `%.17g`;
- `|dt_dc - dt_formula| <value> (tolerance to be set by measurement)`;
- `|dt_dc - dt_diff| <value> (tolerance to be set by measurement)`;
- a final line `result: pass, 0 failure(s)` or `result: FAIL, <N> failure(s)`.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. the sample line is missing from the output;
2. the status is not hit;
3. `t` is not finite;
4. `dt_dc` is not finite;
5. `dt_formula` is not finite;
6. `dt_diff` is not finite;
7. either absolute difference is not finite;
8. either perturbed call is not a hit;
9. either perturbed `t` is not finite;
10. any of `dt_dc`, `dt_formula`, and `dt_diff` is not greater than 0.

While either regression bound remains the words "to be set by measurement", the size of a finite absolute difference does not exit non-zero. The test passes when it prints the sample line and exits 0.

`|dt_dc - dt_formula|` compares the library adjoint with the test's own evaluation of `y₀² / (s (1 + s))` on sub-case A. `|dt_dc - dt_diff|` compares the library adjoint with the central quotient of `intersect_sphere` at `h = c · 2^(−16)`. Both are regression bounds. The accuracy requirement for the partial stays unset.

A bug shared with `intersect_sphere` can make `|dt_dc - dt_diff|` small. A library body that is the axis-parallel expression makes `|dt_dc - dt_formula|` small. The library body is the reverse sweep in [intersect_sphere_dt_dc](kernels/intersect_sphere_dt_dc.md).

- Tolerance: `|dt_dc - dt_formula|` and `|dt_dc - dt_diff|`, in mm², are "to be set by measurement". Status hit, a finite `t`, and a partial greater than 0 are acceptance conditions, not tolerances. This case writes no numeric tolerance.

## VAL-L4-001: Meridional image quality

- Status: Implemented
- Test name: `l4_image_quality_analytic`
- Milestone: L4
- Purpose: one CPU fp64 host function returns the spot diagram, the wavefront, the geometric MTF, and the FFT MTF of one meridional fan through one spherical surface, and the absolute differences from independent formulas are reported.
- Provenance: PROV-0020 and PROV-0021 in [CLEAN_ROOM.md](CLEAN_ROOM.md#provenance-log). The trace is PROV-0002. [ADR-0004](adr/0004-reference-sphere-and-mtf.md) is the decision.

### Fan

Field 0 only. `field_deg` is 0. The pupil radius is the decimal 10 mm. The pupil plane is the decimal −10 mm. The pupil coordinates are the decimals −1, 0, and 1, in that order. Curvature is the fp64 quotient `1.0/50.0`. `n` is 1 and `n_prime` is 1.5. The axial reference point is the decimal 10 mm. The wavelength is the decimal 0.5 µm. Each decimal is the nearest fp64 value.

The ray is the existing ray: origin `(0, Py·ρ, z_p)`, direction `(0, sin θ, cos θ)` with θ = 0, so the direction is `(0, 0, 1)`. The direction is not renormalized. There is no tilt, no decenter, and no finite object. The entrance pupil stays the input disk. The image plane does not refract.

### Paraxial image and reference sphere

The paraxial image point is `(0, 0, z_i)` with

z_i = n′ / ((n′ − n) c).

The test evaluates that expression itself. It does not obtain `z_i` by calling `image_quality_meridional`. The reference sphere is centred at that point. Its radius is `|z_i − z_e|`, with `z_e` the input reference point. `z_e` lies on the chief ray, in image space, after this surface. It is not an exit pupil solved from the entrance-pupil disk. The image plane is z = z_i. The spot coordinate is the (x, y) of the image-space intersection with that plane. The chief ray meets the plane at the paraxial image point, so the spot origin is that point.

### Path and OPD

Image-space propagation does not renormalize the refracted direction. The intersection parameter s on P + s d′ solves `|P + s d′ − C|² = R²`, using d′ as `refract` returned it. The path uses the smallest s ≥ 0. The optical path is n·t + n′·s, with t the object-space intersection distance from the pupil plane. The pupil plane is perpendicular to this fan's rays, so it is the common incident wavefront. OPD = OPL(ray) − OPL(chief ray). Positive OPD means the ray lags the chief ray. The chief sample's OPD is that difference of a value with itself.

The test's spot, path, and OPD for each pupil coordinate come from the VAL-M0-001 axis-parallel closed form at y₀ = Py·ρ, then from the plane and the sphere as written here. Py = −1 uses y₀ = −10 mm in that closed form. The test does not obtain those expected values by calling `image_quality_meridional`, `trace_meridional_ray`, `intersect_sphere`, or `refract`.

### MTF

Geometric MTF, at a spatial frequency ξ in radians per mm, is

|Σ_j exp(i ξ y_j)| / N

with y_j the spot y in mm, N the number of pupil samples, and i the imaginary unit. The checked frequencies are ξ = 0 and ξ = 1. The divisor is the value of the sum at ξ = 0.

FFT MTF uses the same three samples. λ_mm = wavelength_um × 10^−3. The pupil amplitude is

p_j = exp(−i 2π OPD_j / λ_mm).

Positive OPD, a lag, is a negative phase. With N = 3 and sample index n = 0, 1, 2 in pupil order,

X_k = Σ_n p_n exp(+i 2π k n / N),

PSF_k = |X_k|²,

MTF_q = |Σ_k PSF_k exp(+i 2π q k / N)| / Σ_k PSF_k.

The checked bins are q = 0 and q = 1. The sums are a direct discrete Fourier transform. No FFT library is called. The zero-frequency divisor is the sum of the PSF samples. Both MTF values at zero frequency are formed as a positive finite quantity divided by itself.

The geometric-MTF formula uses the test's own spot y values. The FFT-MTF formula uses the test's own OPD values. Neither formula calls the library function.

### Reported error

The test prints:

- a header `VAL-L4-001 l4_image_quality_analytic`;
- the compiler id and version, the build type, and the compile command, in the same role as the header of `l3_sphere_dt_dc_analytic`;
- one input line `inputs field_deg 0 pupil_radius_mm 10 pupil_z_mm -10 Py -1 0 1 curvature <c> n 1 n_prime 1.5 reference_z_mm 10 wavelength_um 0.5`, each value with `%.17g`;
- `z_image <z> z_formula <zf> |z_image - z_formula| <d> (tolerance to be set by measurement)`;
- `radius <r> radius_formula <rf> |radius - radius_formula| <d> (tolerance to be set by measurement)`;
- for each pupil coordinate, `sample Py <py> status refracted spot_x <x> spot_y <y> spot_x_formula <xf> spot_y_formula <yf> opd <opd> opd_formula <of>`, each value with `%.17g`;
- for each of those samples, `|spot_x - spot_x_formula|`, `|spot_y - spot_y_formula|`, and `|opd - opd_formula|`, each followed by `(tolerance to be set by measurement)`;
- for ξ = 0 and ξ = 1, `geo xi <xi> mtf <m> mtf_formula <mf> |mtf - mtf_formula| <d> (tolerance to be set by measurement)`;
- for q = 0 and q = 1, `fft q <q> mtf <m> mtf_formula <mf> |mtf - mtf_formula| <d> (tolerance to be set by measurement)`;
- a final line `result: pass, 0 failure(s)` or `result: FAIL, <N> failure(s)`.

The four products are those printed coordinates, those OPD values, the geometric MTF values, and the FFT MTF values.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. any required line is missing;
2. a sample status is not refracted;
3. the sphere has no s ≥ 0 for a sample;
4. a printed value or a printed absolute difference is not finite;
5. the chief sample's OPD is not 0;
6. either zero-frequency MTF is not 1;
7. either normalization divisor is not finite and greater than 0.

While a regression bound remains the words "to be set by measurement", the size of a finite absolute difference does not exit non-zero. The test passes when it prints the required lines and exits 0.

`|z_image - z_formula|` compares the library's paraxial z with the test's own evaluation of n′ / ((n′ − n) c). `|radius - radius_formula|` compares the library's radius with the test's own `|z_formula − z_e|`. `|spot_x - spot_x_formula|` and `|spot_y - spot_y_formula|` compare the library spot with the test's own image-plane intersection, in mm. `|opd - opd_formula|` compares the library OPD with the test's own OPL difference, in mm. `|mtf - mtf_formula|` compares each library MTF with the test's own sum at that ξ or q. All of those are regression bounds. The accuracy requirement stays unset.

A misreading of z_i, of the sphere quadratic, or of either sum, copied into both the library and this test, makes the corresponding difference small and is not caught. The library body is the trace plus the sums in [image_quality](kernels/image_quality.md). A body that is only the closed form is not this function.

- Tolerance: `|z_image - z_formula|` and `|radius - radius_formula|`, in mm; `|spot_x - spot_x_formula|` and `|spot_y - spot_y_formula|`, in mm, for each pupil coordinate; `|opd - opd_formula|`, in mm, for each pupil coordinate; and `|mtf - mtf_formula|`, dimensionless, for geometric MTF at ξ = 0 and ξ = 1 and for FFT MTF at q = 0 and q = 1, are "to be set by measurement". A refracted status, a finite smallest s ≥ 0, a chief OPD equal to 0, and a zero-frequency MTF equal to 1 are acceptance conditions, not tolerances. This case writes no numeric tolerance.

## VAL-L5-001: Published plano-convex lens

- Status: Implemented
- Test name: `l5_reference_design_analytic`
- Milestone: L5
- Purpose: one CPU fp64 test traces one published plano-convex lens, object at infinity, on axis, through the existing function `trace_meridional_two_surfaces`, and reports the absolute differences from the test's own closed form.
- Provenance: PROV-0022 and PROV-0023 in [CLEAN_ROOM.md](CLEAN_ROOM.md#provenance-log). The trace is PROV-0013 and PROV-0002. This case adds no kernel and no host function. The page is [reference_design](kernels/reference_design.md).

### Design

The design is problem 1(k) in James P. C. Southall, *Mirrors, Prisms and Lenses: A Text-Book of Geometrical Optics*, enlarged and revised edition, The Macmillan Company, New York, 1923, Chapter XI, Problems, book pages 384–385. The problem states: glass lenses surrounded by air `(n=1, n'=1.5)`. Item (k) states: "A plano-convex lens with its curved surface, of radius 5 cm., turned towards the incident light; d=+5 cm."

The curved surface is the first surface. It is convex toward the incident light, so its centre lies at +z from the vertex. That is `R = +50` mm and curvature `c = 1.0/50.0` mm⁻¹. The second surface is the plane, `c₂ = 0`. The thickness is positive toward +z, `τ = 50` mm. The glass index is `n′ = 1.5`. Air on both sides is `n = 1` and `n″ = 1`. Each of 50, 1, and 1.5 is the nearest fp64 value of that decimal. One centimetre is ten millimetres, so the book's 5 cm is 50 mm.

The book's answer row for this item is the author's paraxial cardinal-point result. It is not an expected value of this case. The test does not read an answer-row length.

### Ray

The pupil is an input disk. The book does not give a pupil, a field, or a ray height. The test uses field 0 degrees, pupil radius 10 mm, pupil plane −10 mm, and `Py = 1`, so the ray height is `y₀ = 10` mm. Those four numbers are test inputs. The ray is the existing ray: origin `(0, y₀, z_p)`, direction `(0, sin θ, cos θ)` with `θ = 0`, so the direction is `(0, 0, 1)`. The direction is not renormalized. There is no tilt, no decenter, and no finite object.

The call is `trace_meridional_two_surfaces` with `field_deg = 0`, `pupil_y = 1`, `pupil_radius_mm = 10`, `pupil_z_mm = -10`, `curvature = 1.0/50.0`, `n = 1`, `n_prime = 1.5`, `thickness_mm = 50`, `curvature_2 = 0`, `n_after = 1`.

### Closed form

The performance number is `z_cross`, in mm: the distance from the second vertex to the axis crossing of the outgoing ray. The test recomputes it from the published prescription by the closed form below. It does not obtain the expected value by calling `trace_meridional_two_surfaces`, `intersect_sphere`, or `refract`.

With `μ₁ = n/n′`, `s = √(1 − c² y₀²)`, and `z₀ = −10` mm:

- `z_s = c y₀² / (1 + s)`, `t₁ = z_s − z₀`, `P₁ = (0, y₀, z_s)`, `n̂₁ = (0, −c y₀, s)`;
- `k₁ = 1 − μ₁² c² y₀²`, `M₁ = −c y₀ (√k₁ − μ₁ s)`, `N₁ = μ₁ + s (√k₁ − μ₁ s)`, `d₁′ = (0, M₁, N₁)`;
- transfer `P₀₂ = (0, y₀, z_s − τ)`, direction copied and not renormalized;
- plane, `μ₂ = n′/n″`: `t₂ = (τ − z_s) / N₁`, `P₂ = (0, y₀ + t₂ M₁, 0)`, `k₂ = 1 − μ₂² M₁²`, `M₂ = μ₂ M₁`, `N₂ = √k₂`, `d₂′ = (0, M₂, N₂)`;
- `z_cross = −P₂_y N₂ / M₂`.

This is the VAL-M0-001 axis-parallel form, the VAL-L1-003 transfer, and the VAL-M0-001 plane form, evaluated in the test at the published `c`, `τ`, and indices. The library value of `z_cross` is that same last quotient applied to the library's second-surface point and direction.

### Reported error

The test prints:

- a header `VAL-L5-001 l5_reference_design_analytic`;
- the compiler id and version, the build type, and the compile command, in the same role as the header of `l4_image_quality_analytic`;
- one input line `inputs radius_cm 5 thickness_cm 5 n 1 n_prime 1.5 n_after 1 curvature <c> thickness_mm 50 field_deg 0 pupil_radius_mm 10 pupil_z_mm -10 Py 1`, each value with `%.17g`;
- `surface1 status refracted t <t> t_formula <tf> |t - t_formula| <d> (tolerance to be set by measurement) max|P - P_formula| <dp> (tolerance to be set by measurement) max|d_prime - d_prime_formula| <dd> (tolerance to be set by measurement)`;
- `transfer |y - y_formula| <dy> (tolerance to be set by measurement) |z - z_formula| <dz> (tolerance to be set by measurement) max|d - d_formula| <dd> (tolerance to be set by measurement)`;
- `surface2 status refracted t <t> t_formula <tf> |t - t_formula| <d> (tolerance to be set by measurement) max|P - P_formula| <dp> (tolerance to be set by measurement) max|d_prime - d_prime_formula| <dd> (tolerance to be set by measurement)`;
- `z_cross <z> z_cross_formula <zf> |z_cross - z_cross_formula| <d> (tolerance to be set by measurement)`;
- a final line `result: pass, 0 failure(s)` or `result: FAIL, <N> failure(s)`.

Every printed value uses `%.17g`. `z_cross` is the performance number. The other printed differences are the trace of the same prescription.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. any required line is missing;
2. either surface status is not refracted;
3. a printed value or a printed absolute difference is not finite;
4. an x component of either intersection point or either direction is not 0;
5. the test's own closed form has `k₁ < 0`, `k₂ < 0`, `t₁ ≤ 0`, `t₂ ≤ 0`, `N₁ = 0`, or `M₂ = 0`.

While a regression bound remains the words "to be set by measurement", the size of a finite absolute difference does not exit non-zero. The test passes when it prints the required lines and exits 0.

`|t - t_formula|` compares each library intersection distance with the test's own `t₁` or `t₂`, in mm. `max|P - P_formula|` compares each library intersection point with the test's own `P₁` or `P₂`, in mm. `max|d_prime - d_prime_formula|` compares each library refracted direction with the test's own `d₁′` or `d₂′`. `|y - y_formula|` and `|z - z_formula|` compare the library transferred origin with the test's own `P₀₂`, in mm. `max|d - d_formula|` compares the library transferred direction with the test's own `d₁′`. `|z_cross - z_cross_formula|` compares the axis-crossing distance formed from the library point and direction with the test's own `z_cross`, in mm. All of those are regression bounds. The accuracy requirement stays unset.

A bug shared with `intersect_sphere` and `refract` keeps the point and direction differences small. That limit is the one already recorded for the VAL-M0-001 algebra. The final quotient for `z_cross` is written in the test for both the library outputs and the closed form, so a mistake in that quotient alone stays small. The point and direction comparisons do not use that quotient. The book's paraxial row is a different quantity from this finite-height ray, so agreement with that row is not evidence about `z_cross`.

- Tolerance: `|t - t_formula|` at surface 1 and at surface 2, in mm; `max|P - P_formula|` at surface 1 and at surface 2, in mm; `max|d_prime - d_prime_formula|` at surface 1 and at surface 2, dimensionless; `|y - y_formula|` and `|z - z_formula|`, in mm; `max|d - d_formula|`, dimensionless; and `|z_cross - z_cross_formula|`, in mm, are "to be set by measurement". A refracted status on both surfaces, finite printed values, and a zero x component are acceptance conditions, not tolerances. This case writes no numeric tolerance.

## VAL-L6-001: Plano-convex curvature search

- Status: Implemented
- Test name: `l6_plano_curvature_analytic`
- Milestone: L6
- Purpose: one CPU fp64 host function, `optimize_plano_curvature`, searches the first-surface curvature of one plano-convex lens the existing trace can already evaluate, and the test reports the absolute differences from the test's own closed form.
- Provenance: PROV-0024 in [CLEAN_ROOM.md](CLEAN_ROOM.md#provenance-log). The prescription is PROV-0022. The trace is PROV-0013 and PROV-0002. The page is [optimize_plano_curvature](kernels/optimize_plano_curvature.md).

### Lens

The lens is the VAL-L5-001 prescription with the curvature left free. The design is problem 1(k) in James P. C. Southall, *Mirrors, Prisms and Lenses* (1923), PROV-0022: glass in air, `n = 1`, `n′ = 1.5`, `n″ = 1`, curved surface first and convex toward the incident light, thickness `d = +5` cm. In millimetres that is `τ = 50`, `n_after = 1`, and the published curvature `c* = 1.0/50.0`. The second surface is the plane, `c₂ = 0`, fixed inside the function. Each of 50, 1, 1.5, 10, 0.01, and 0.03 is the nearest fp64 value of that decimal. `iterations` is the integer 8. These are test inputs. They are not tolerances.

The book's paraxial answer row is not an expected value of this case. The test does not read it.

### Ray

The pupil is an input disk: field 0 degrees, pupil radius 10 mm, pupil plane −10 mm, `Py = 1`, so `y₀ = 10` mm and `z₀ = −10` mm. The ray direction is `(0, sin θ, cos θ)` with `θ = 0`, so the direction is `(0, 0, 1)`. It is not renormalized. There is no tilt, no decenter, and no finite object.

The test calls `optimize_plano_curvature` with `curvature_lo = 0.01`, `curvature_hi = 0.03`, `iterations = 8`, `target_direction_y = T`, `field_deg = 0`, `pupil_y = 1`, `pupil_radius_mm = 10`, `pupil_z_mm = -10`, `n = 1`, `n_prime = 1.5`, `thickness_mm = 50`, `n_after = 1`, and a span of length 10. The function passes `curvature_2 = 0`. It does not receive `c*`.

### Merit

The merit at a trial curvature is the square of the error in the outgoing meridional direction cosine. Let `T` be the target. On a sample where both surfaces hit and refract, the merit is `(second_refraction.direction.y − T) * (second_refraction.direction.y − T)`. The direction is used as `refract` returned it. On a miss or on total internal reflection the merit is a quiet NaN.

`T` is the closed-form `M₂` at `c*`, written below. The test computes `T` from that expression. It does not obtain `T`, or the expected curvature, by calling `trace_meridional_two_surfaces`, `intersect_sphere`, `refract`, or `optimize_plano_curvature`.

With `μ₁ = n/n′` and `μ₂ = n′/n″`:

- `s = √(1 − c² y₀²)`, `k₁ = 1 − μ₁² c² y₀²`, `g = √k₁ − μ₁ s`;
- `M₁ = −c y₀ g`, `N₁ = μ₁ + s g`, `z_s = c y₀² / (1 + s)`, `t₁ = z_s − z₀`;
- `t₂ = (τ − z_s) / N₁`, `k₂ = 1 − μ₂² M₁²`, `M₂ = μ₂ M₁`.

This is the direction half of the VAL-L5-001 closed form. `M₂` is the closed-form value of `second_refraction.direction.y` for this ray. The closed-form merit is `φ(c) = (M₂(c) − T)²` with `T = M₂(c*)`. `curvature_formula` is `1.0/50.0`. `merit_formula` is the test's own `φ(c*)`.

### Search

The search bracket is `[0.01, 0.03]`, which contains `c*` in fp64. The search is a derivative-free bracket search. One interior sample is reused. The ratio `ρ` is the positive root of `ρ² + ρ − 1 = 0`, so `ρ = (√5 − 1)/2` and `1 − ρ = ρ²`. It is computed in fp64 as `(std::sqrt(5.0) - 1.0) / 2.0`. On a bracket `[a, a + h]` the interior samples sit at `a + (1 − ρ) h` and `a + ρ h`. Discarding the upper end leaves `[a, a + ρ h]`, of length `ρ h`, and the old lower sample is the new upper sample. Discarding the lower end leaves `[a + (1 − ρ) h, a + h]`, also of length `ρ h`, and the old upper sample is the new lower sample. An equal merit discards the upper end. This case states no convergence rate. The iteration count is an input, not a bound on `|c − c*|`.

Set `a = curvature_lo`, `b = curvature_hi`, and `h = b − a`. Evaluate `c = a + (1.0 - ρ) * h` and `d = a + ρ * h`, and write those curvatures to the sample span in that order. Then, `iterations` times: if `fc <= fd`, including equality, keep the lower side and evaluate the new lower sample; otherwise keep the upper side and evaluate the new upper sample. Append only the newly evaluated curvature. Recompute `h` as `b - a`. A NaN comparison is false, so a non-finite merit takes the upper-side branch. After the loop the final bracket is `[a, b]`. The returned curvature is the evaluated sample that lies in the final bracket and has the smallest merit. An equal merit returns the smaller curvature. The returned merit is that sample's merit. `evaluations` is `2 + iterations`.

The function returns false, and writes nothing, if `iterations < 1`, if `curvature_hi <= curvature_lo`, or if `sample_curvatures.size()` is not `iterations + 2`.

### Reported error

The test prints:

- a header `VAL-L6-001 l6_plano_curvature_analytic`;
- the compiler id and version, the build type, and the compile command, in the same role as the header of `l5_reference_design_analytic`;
- one input line `inputs curvature_lo <lo> curvature_hi <hi> iterations 8 curvature_formula <c*> target_direction_y <T> radius_cm 5 thickness_cm 5 n 1 n_prime 1.5 n_after 1 thickness_mm 50 curvature_2 0 field_deg 0 pupil_radius_mm 10 pupil_z_mm -10 Py 1`, each value with `%.17g`;
- `search evaluations <n> bracket_lo <a> bracket_hi <b> curvature <c> curvature_formula <cf> |curvature - curvature_formula| <d> (tolerance to be set by measurement) merit <m> merit_formula <mf> |merit - merit_formula| <dm> (tolerance to be set by measurement)`;
- `endpoints merit_lo <ml> merit_hi <mh>`;
- `returned status refracted direction_y <dy>`;
- a final line `result: pass, 0 failure(s)` or `result: FAIL, <N> failure(s)`.

Every printed value uses `%.17g`.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. any required line is missing;
2. `optimize_plano_curvature` returns false;
3. `evaluations` is not 10;
4. the first sample is not `curvature_lo + (1.0 - ρ) * h0`, or the second sample is not `curvature_lo + ρ * h0`, with `h0 = curvature_hi - curvature_lo` and the same expression for `ρ`;
5. a sample lies outside `[curvature_lo, curvature_hi]`;
6. the reported bracket fails `curvature_lo <= bracket_lo < bracket_hi <= curvature_hi`, or fails `bracket_hi - bracket_lo < curvature_hi - curvature_lo`;
7. the returned curvature is not a sample inside the reported bracket;
8. the test's recomputed merit at the returned curvature is greater than its recomputed merit at any sample inside that bracket, or an equal recomputed merit has a smaller curvature than the one returned;
9. the reported merit differs from that recomputation;
10. the recomputed merit at the returned curvature is greater than the recomputed merit at either initial endpoint;
11. any evaluated sample or either endpoint is not a hit and a refraction on both surfaces;
12. a printed value or a printed absolute difference is not finite;
13. an x component of either intersection point or either direction on any evaluated sample is not 0;
14. the test's own closed form at `0.01`, at `0.03`, or at `c*` has `k₁ < 0`, `k₂ < 0`, `t₁ ≤ 0`, `t₂ ≤ 0`, or `N₁ = 0`.

The merit recomputation is `(direction.y - T) * (direction.y - T)` from a fresh call to `trace_meridional_two_surfaces`. While a regression bound remains the words "to be set by measurement", the size of a finite absolute difference does not exit non-zero.

`|curvature - curvature_formula|` compares the returned curvature with `1.0/50.0`, in mm⁻¹. `|merit - merit_formula|` compares the returned merit with the test's own `φ(c*)`, dimensionless. Both are regression bounds. The bracket comparisons, the sample identities, the argmin, the endpoint comparison, a hit, a refracted status, a finite value, and a zero x component are acceptance conditions, not tolerances.

A bug shared with `intersect_sphere` and `refract` can move the traced direction and, if the same algebra is copied into the test, the target. That limit is the one already recorded for the VAL-M0-001 algebra. The merit uses the outgoing direction cosine. For this plane second surface, `M₂` does not use the hit point, so a transfer error that changes only the point can leave the merit unchanged. VAL-L5-001 compares that point. The test checks the first two sample locations and the argmin inside the reported bracket. It does not replay the later bracket nodes. A body that skips the stated update can still satisfy those checks. The kernel page requires the update. This case sets no numeric tolerance. This case states no convergence rate.

- Tolerance: `|curvature - curvature_formula|`, in mm⁻¹, and `|merit - merit_formula|`, dimensionless, are "to be set by measurement". A hit and a refraction on both surfaces, finite printed values, a zero x component, the bracket nesting and shrinkage, the first two sample locations, the argmin inside the bracket, and a returned merit no larger than either endpoint merit are acceptance conditions, not tolerances. This case writes no numeric tolerance. The accuracy requirement stays unset.

## VAL-L7-001: One-ray trace_sphere launch timing

- Status: Implemented
- Test names: `l7_trace_sphere_bench_metal` (on the Apple machine) and `l7_trace_sphere_bench_cuda` (on the NVIDIA machine), run from the same commit.
- Kernel spec: [trace_sphere](kernels/trace_sphere.md)
- Milestone: L7
- Purpose: the existing single-ray `trace_sphere` kernel is launched one ray at a time on Metal and on CUDA, and the host interval of those launches is recorded.
- Provenance: PROV-0025 in [CLEAN_ROOM.md](CLEAN_ROOM.md#provenance-log). The launches are the existing `trace_sphere_metal` and `trace_sphere_cuda`. The optical comparison is VAL-M1-001. The clock is `std::chrono::steady_clock`.

### Workload

Each repetition calls the existing launch seven times, once for each VAL-M0-001 sub-case, in order A, B, C, D, E, F, G, the order and the scalars of `m1_parity::make_sub_cases`. Seven launches are the timed section. One warmup repetition of those same seven launches runs first. Its tick count is printed and excluded from the minimum, the median, and the maximum. Three timed repetitions follow. These counts are workload inputs. They are not tolerances and they are not a speed.

The clock is `std::chrono::steady_clock`. Before the seven calls, the test records `steady_clock::now()`. After the seven calls return, it records `steady_clock::now()` again. The printed tick count is the `count()` of the later time point minus the earlier one. The program `static_assert`s that `steady_clock::is_steady` is true and that `steady_clock::rep` is an integral type. The timed section contains only those seven launch calls. Printing, the CPU reference, and the residuals stay outside it.

`trace_sphere_metal` waits with `waitUntilCompleted` before it returns. `trace_sphere_cuda` waits with `cudaDeviceSynchronize` before it copies the result and returns. The host interval includes that wait and the rest of the existing function. The test does not move the wait, hoist the setup, or add a device timestamp. The test adds no batch API and no public library function. It does not change the inputs, expected values, or tolerances of VAL-M0-001 through VAL-L6-001.

### Inputs

The seven sub-cases are the VAL-M0-001 inputs already used by `m1_parity::make_sub_cases`, in that order. The reference is `intersect_sphere` and `refract` on the original fp64 inputs. Residuals are host fp64 from the fp32 inputs promoted back and the GPU outputs, as in VAL-M1-001.

### Reported error

Each test prints:

- a header `VAL-L7-001 l7_trace_sphere_bench_metal` or `VAL-L7-001 l7_trace_sphere_bench_cuda`;
- the device name, and on CUDA the driver and runtime versions from `cuda_runtime_info`;
- the GPU compiler, SDK, floating-point flags, build type, and compile command, in the same role as the VAL-M1-001 parity test;
- `clock std::chrono::steady_clock is_steady 1 period_num <num> period_den <den>`;
- `workload launches_per_repetition 7 warmup_repetitions 1 timed_repetitions 3 order ABCDEFG`;
- `warmup repetition 1 ticks <count>`, then the seven sub-case blocks for that repetition;
- `timed repetition <i> ticks <count> (tolerance to be set by measurement)`, then the seven sub-case blocks, for `i` from 1 to 3;
- `variance samples 3 minimum <min> median <med> maximum <max> (tolerance to be set by measurement)`;
- `result: pass, 0 failure(s)` or `result: FAIL, <N> failure(s)`.

Sub-case lines use the VAL-M1-001 labels and `%.9e` errors, with the VAL-M1-001 tolerance. Tick counts are decimal integers. After the three timed counts are sorted into nondecreasing order, the minimum is the first, the median is the second, and the maximum is the third. Every warmup launch and every timed launch is compared with the CPU fp64 reference.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. a tick count is negative;
2. an optical error is not finite;
3. a status does not match the reference;
4. a sub-case is missing;
5. a launch fails;
6. an optical error is above its VAL-M1-001 bound;
7. the printed minimum, median, and maximum disagree with that sort of the three timed counts.

The size of a finite tick count, including zero, does not fail the test. The warmup count is excluded from the minimum, the median, and the maximum. No timed repetition is discarded.

- Tolerance: the optical quantities use the VAL-M1-001 bounds, unchanged: 8e-6 mm for `|t − t_ref|`, max `|P − P_ref|`, and `|F(P)|`; 8e-7 mm for `|P − (P₀ + t·d)|`; 2e-7 for max `|n̂ − n̂_ref|`, max `|d′ − d′_ref|`, and `||d′| − 1|`; 8e-8 for the Snell residual; 0 for `|P_x|` and `|d′_x|`. The elapsed tick count, in `steady_clock` ticks, is "to be set by measurement". A nonnegative tick count, a status match, a finite optical value, a present sub-case, a successful launch, and a summary that matches the sorted samples are acceptance conditions, not tolerances. This case writes no numeric tick tolerance. The accuracy requirement stays unset.

## VAL-L8-001: Real-time spot image

- Status: Implemented
- Test name: `l8_spot_viewer`
- Milestone: L8
- Purpose: the test executable presents the spot coordinates `image_quality_meridional` already computes as one offscreen image, and each frame is the image of the spots from the call made in that iteration.
- Provenance: PROV-0026 in [CLEAN_ROOM.md](CLEAN_ROOM.md#provenance-log). The spots are PROV-0021. The trace is PROV-0002. The reference-sphere geometry is PROV-0020. The page is [image_quality](kernels/image_quality.md).

### Image

The viewer owns one image, 32 by 32 pixels, one byte per pixel, row-major, in `tests/l8_spot_viewer.cpp`. Byte 0 is clear. Byte 1 is a mark. The image is that array. It is not a window, not a file, and not a Metal texture. The test links `sagitta::core` only. It is not a public function. It has no Metal implementation and no CUDA implementation. It does not change `image_quality_meridional` or any other function.

Each frame clears every byte to 0, then marks one pixel per current spot. With `std::lround` from `<cmath>`:

- `pixel_x = 16 + std::lround(spot_x_mm * 16.0)`
- `pixel_y = 16 - std::lround(spot_y_mm * 16.0)`
- the byte index is `pixel_y * 32 + pixel_x`

`16`, `32`, and `16.0` are mapping constants. They are not tolerances and they are not an accuracy requirement. Optical +y decreases `pixel_y`. The viewer writes a mark only when the status is `evaluated` and both indices lie in `0 .. 31`. The test contains the same two formulas in its own function. That function does not call the viewer's mapping, and it does not read a mark to discover the expected index. It maps the spots from a fresh `image_quality_meridional` call.

### Frames

The frame loop iterates twice, and both iterations run the same body. The body reads the pupil span current for that iteration, calls `image_quality_meridional`, clears the image, and marks the current spots. `frames 2` is the iteration count. It is not a rate. The executable prints no time, no period, and no frame rate. The test does not open a window.

Frame 1's pupil coordinates are the decimals −1, 0, and 1, in that order. Frame 2's pupil coordinate is the decimal 0 only. The other scalars are the VAL-L4-001 fan, used as call inputs and not as a change to that case. Field is 0 degrees. Pupil radius is the decimal 10 mm. Pupil plane is the decimal −10 mm. Curvature is the fp64 quotient `1.0/50.0`. `n` is 1 and `n_prime` is 1.5. The axial reference point is the decimal 10 mm. The wavelength is the decimal 0.5 µm. Each decimal is the nearest fp64 value. The ray direction stays `(0, sin θ, cos θ)` with θ = 0. The pupil stays an input disk. The frequency span and the FFT-bin span are empty on both frames, and the MTF output spans are empty. The viewer does not draw `opd_mm`, `geo_mtf`, `fft_mtf`, `z_image_mm`, or `radius_mm`.

The fresh spots are a separate call, made by the test with that frame's inputs. The expected pixel comes from the test's mapping of those fresh spots. `pixel_x` and `pixel_y` on a sample line are that mapping. `mark` is the byte read at that index. The printed status word `refracted` is the word VAL-L4-001 already prints for `ImageQualityStatus::evaluated`. `marked_count` is the number of bytes equal to 1 after that frame.

### Reported error

The test prints:

- a header `VAL-L8-001 l8_spot_viewer`;
- the compiler id and version, the build type, and the compile command, in the same role as VAL-L4-001;
- `frames 2`;
- `image width 32 height 32 clear 0 mark 1 origin_x 16 origin_y 16 scale 16`;
- one scalar line `inputs field_deg 0 pupil_radius_mm 10 pupil_z_mm -10 curvature <c> n 1 n_prime 1.5 reference_z_mm 10 wavelength_um 0.5`, each value with `%.17g`;
- `frame 1 pupil_count 3 Py -1 0 1 marked_count 3`, the three pupil values with `%.17g`;
- for each frame-1 sample, in pupil order, `frame 1 sample Py <py> status refracted spot_x <x> spot_y <y> spot_x_fresh <xf> spot_y_fresh <yf> pixel_x <ix> pixel_y <iy> mark 1`, each millimetre with `%.17g` and each index as a decimal integer;
- for each of those samples, `frame 1 |spot_x - spot_x_fresh| <d> (tolerance to be set by measurement)` and the same line for `|spot_y - spot_y_fresh|`;
- `frame 2 pupil_count 1 Py 0 marked_count 1`, that pupil value with `%.17g`;
- `frame 2 sample Py <py> status refracted spot_x <x> spot_y <y> spot_x_fresh <xf> spot_y_fresh <yf> pixel_x <ix> pixel_y <iy> mark 1`;
- `frame 2 |spot_x - spot_x_fresh| <d> (tolerance to be set by measurement)` and the same line for `|spot_y - spot_y_fresh|`;
- for each frame-1 expected pixel that is not frame 2's expected pixel, `frame 2 marginal pixel_x <ix> pixel_y <iy> mark 0`;
- `result: pass, 0 failure(s)` or `result: FAIL, <N> failure(s)`.

### Acceptance

The test exits non-zero, and fails, if any of the following is true:

1. any required line is missing;
2. the frame body runs a count other than 2;
3. `image_quality_meridional` returns false on either frame;
4. a presented status is not `evaluated`;
5. a viewer spot, a fresh spot, or a printed absolute difference is not finite;
6. an expected pixel index lies outside `0 .. 31`;
7. two expected pixels of the same frame are the same index;
8. the byte at an expected pixel is not 1;
9. `marked_count` is not 3 on frame 1, or not 1 on frame 2;
10. a frame-1 marginal pixel is still 1 on frame 2.

A finite absolute difference, of any size, does not by itself fail. An `evaluated` status, a finite spot, a mark on the test's expected pixel, a `marked_count` equal to the current pupil count, and a clear marginal pixel on frame 2 are acceptance conditions, not tolerances.

`|spot_x - spot_x_fresh|` and `|spot_y - spot_y_fresh|` compare the millimetres the viewer mapped with the fresh call, in mm. Both regression bounds are the words "to be set by measurement". The accuracy requirement stays unset. While a bound remains those words, the size of a finite absolute difference does not exit non-zero. A miss of the expected pixel does exit non-zero.

The fresh call uses the same function as the viewer, so a bug in the function moves both pixels together and keeps the mark matched. VAL-L4-001 remains the optical comparison and is unchanged. A mapping typo copied into both the viewer and the test keeps the mark matched as well. This case requires the two copies of the formula above.

- Tolerance: `|spot_x - spot_x_fresh|` and `|spot_y - spot_y_fresh|`, in mm, for each presented sample, are "to be set by measurement". A mark on the test's expected pixel, a `marked_count` of 3 then 1, distinct expected pixels, an in-range index, an `evaluated` status, and a clear frame-1 marginal pixel on frame 2 are acceptance conditions, not tolerances. The mapping constants `32`, `16`, and `16.0` are not tolerances. This case writes no numeric tolerance. The accuracy requirement stays unset.
