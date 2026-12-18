# optimize_plano_curvature

Status: Accepted (test: `l6_plano_curvature_analytic`)
Roadmap item: [L6](../ROADMAP.md#l6)

Host function. CPU fp64. It is not a GPU kernel. It has no Metal implementation and no CUDA implementation. Each evaluation calls `trace_meridional_two_surfaces` and no other trace. It does not call `fused_silica_malitson`, `image_quality_meridional`, or `intersect_sphere_dt_dc`. It does not change `intersect_sphere`, `refract`, `meridional_ray_at_infinity`, `trace_meridional_ray`, the fan, the transfer, `trace_sphere`, or the adjoint. The second-surface curvature passed to the trace is `0`.

## Math

The free parameter is the first-surface curvature `c`, in mm⁻¹. The second surface is the plane, `c₂ = 0`, fixed inside the function. The object is at infinity and the ray is on axis. The pupil is an input disk. Field is degrees. The ray direction is `(0, sin θ, cos θ)` and is not renormalized.

The lens is the VAL-L5-001 prescription with the curvature left free. Problem 1(k) in Southall, *Mirrors, Prisms and Lenses* (1923), PROV-0022: glass in air, `n = 1`, `n′ = 1.5`, `n″ = 1`, curved surface first and convex toward the incident light, thickness `d = +5` cm. In millimetres that is `τ = 50` and `n_after = 1`. The published curvature is `c* = 1.0/50.0`. The checked call uses field 0 degrees, pupil radius 10 mm, pupil plane −10 mm, and `Py = 1`, so `y₀ = 10` mm and `z₀ = −10` mm. The direction is `(0, 0, 1)`. There is no tilt, no decenter, and no finite object. The function does not receive `c*`.

Let `T` be the target direction cosine. On a sample where both surfaces hit and refract, the merit is `(second_refraction.direction.y − T) * (second_refraction.direction.y − T)`. The direction is used as `refract` returned it. On a miss or on total internal reflection the merit is a quiet NaN.

`T` is the closed-form `M₂` at `c*`. The host function does not contain that closed form. The test computes `T` from the expression below. It does not obtain `T`, or the expected curvature, by calling `trace_meridional_two_surfaces`, `intersect_sphere`, `refract`, or `optimize_plano_curvature`. The book's paraxial answer row is not an expected value.

With `μ₁ = n/n′` and `μ₂ = n′/n″`:

- `s = √(1 − c² y₀²)`, `k₁ = 1 − μ₁² c² y₀²`, `g = √k₁ − μ₁ s`;
- `M₁ = −c y₀ g`, `N₁ = μ₁ + s g`, `z_s = c y₀² / (1 + s)`, `t₁ = z_s − z₀`;
- `t₂ = (τ − z_s) / N₁`, `k₂ = 1 − μ₂² M₁²`, `M₂ = μ₂ M₁`.

This is the direction half of the VAL-L5-001 closed form. `M₂` is the closed-form value of `second_refraction.direction.y` for this ray. The closed-form merit is `φ(c) = (M₂(c) − T)²` with `T = M₂(c*)`.

The search bracket is `[0.01, 0.03]`, which contains `c*` in fp64. The search is a derivative-free bracket search. One interior sample is reused. The ratio `ρ` is the positive root of `ρ² + ρ − 1 = 0`, so `ρ = (√5 − 1)/2` and `1 − ρ = ρ²`. It is computed in fp64 as `(std::sqrt(5.0) - 1.0) / 2.0`. On a bracket `[a, a + h]` the interior samples sit at `a + (1 − ρ) h` and `a + ρ h`. Discarding the upper end leaves `[a, a + ρ h]`, of length `ρ h`, and the old lower sample `a + (1 − ρ) h = a + ρ² h` is the new upper sample. Discarding the lower end leaves `[a + (1 − ρ) h, a + h]`, also of length `ρ h`, and the old upper sample is the new lower sample. An equal merit discards the upper end. This page states no convergence rate. The iteration count is an input, not a bound on `|c − c*|`.

Set `a = curvature_lo`, `b = curvature_hi`, and `h = b − a`. Evaluate

- `c = a + (1.0 - ρ) * h`, merit `fc`;
- `d = a + ρ * h`, merit `fd`.

Write those curvatures to the sample span, in that order. Then, `iterations` times: if `fc <= fd`, including equality, keep the lower side, set `b = d`, `d = c`, `fd = fc`, `h = b - a`, `c = a + (1.0 - ρ) * h`, and evaluate `fc`; otherwise set `a = c`, `c = d`, `fc = fd`, `h = b - a`, `d = a + ρ * h`, and evaluate `fd`. Append only the newly evaluated curvature. Recompute `h` as `b - a`. A NaN comparison is false, so a non-finite merit takes the `otherwise` branch. After the loop the final bracket is `[a, b]`. The returned curvature is the evaluated sample that lies in the final bracket and has the smallest merit. An equal merit returns the smaller curvature. The returned merit is that sample's merit. `evaluations` is `2 + iterations`.

The function returns false, and writes nothing, if `iterations < 1`, if `curvature_hi <= curvature_lo`, or if `sample_curvatures.size()` is not `iterations + 2`.

## Inputs

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| curvature_lo, curvature_hi | Search bracket for the first-surface curvature | mm⁻¹ | scalars | fp64 | no GPU implementation |
| iterations | Number of bracket updates | 1 | scalar | int | no GPU implementation |
| target_direction_y | Target outgoing meridional direction cosine T | 1 | scalar | fp64 | no GPU implementation |
| field_deg | Field angle, passed to the existing trace | degree | scalar | fp64 | no GPU implementation |
| pupil_y | Normalized pupil coordinate Py | 1 | scalar | fp64 | no GPU implementation |
| pupil_radius_mm | Entrance-pupil radius | mm | scalar | fp64 | no GPU implementation |
| pupil_z_mm | Entrance-pupil plane | mm | scalar | fp64 | no GPU implementation |
| n, n_prime | Indices before and inside the lens | 1 | scalars | fp64 | no GPU implementation |
| thickness_mm | Vertex thickness τ, positive toward +z | mm | scalar | fp64 | no GPU implementation |
| n_after | Index after the second surface | 1 | scalar | fp64 | no GPU implementation |
| sample_curvatures | Span that receives the evaluated curvatures | mm⁻¹ | iterations + 2 | fp64 | no GPU implementation |

## Outputs

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| curvature | Evaluated sample in the final bracket with the smallest merit | mm⁻¹ | scalar | fp64 | no GPU implementation |
| merit | That sample's merit | 1 | scalar | fp64 | no GPU implementation |
| bracket_lo, bracket_hi | Final bracket `[a, b]` | mm⁻¹ | scalars | fp64 | no GPU implementation |
| evaluations | `2 + iterations` | 1 | scalar | int | no GPU implementation |
| sample_curvatures | Evaluated curvatures, in evaluation order | mm⁻¹ | iterations + 2 | fp64 | no GPU implementation |

On the false return, `sample_curvatures` and the result struct are left unwritten.

## Precision

The search is fp64 on the host. No compensated or double-single arithmetic is used. Contraction follows the CPU compiler's default. The test prints that compiler's flags. There are no GPU flags, because there is no GPU code. The regression bounds on `|curvature - curvature_formula|` and `|merit - merit_formula|` in [VAL-L6-001](../VALIDATION.md#val-l6-001-plano-convex-curvature-search) are the words "to be set by measurement". The accuracy requirement stays unset. This page states no convergence rate.

## Tests

[VAL-L6-001](../VALIDATION.md#val-l6-001-plano-convex-curvature-search). The test executable contains the closed form above as its own expressions. It does not obtain `T` or `c*` by calling the trace or this function.

## Parity

No Metal implementation. No CUDA implementation. No parity test.

## Provenance

PROV-0024 for the host function and the test. The trace is PROV-0013 and PROV-0002. The prescription is PROV-0022. The closed form and the bracket update are written in VAL-L6-001.
