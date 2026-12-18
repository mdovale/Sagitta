# reference design

Status: Accepted (test: `l5_reference_design_analytic`)
Roadmap item: [L5](../ROADMAP.md#l5)

This case adds no kernel and no host function. The trace is the existing `trace_meridional_two_surfaces`. It is CPU fp64. It has no Metal implementation and no CUDA implementation for this prescription. It does not call `fused_silica_malitson`, `image_quality_meridional`, or `intersect_sphere_dt_dc`. It does not change `intersect_sphere`, `refract`, `meridional_ray_at_infinity`, `trace_meridional_ray`, the fan, the transfer, `trace_sphere`, or the adjoint.

## Math

The object is at infinity. The ray is on axis. The design is problem 1(k) in Southall, *Mirrors, Prisms and Lenses* (1923), PROV-0022. Glass in air: `n = 1`, `n′ = 1.5`, `n″ = 1`. The curved surface is first and convex toward the incident light, so its centre lies at +z from the vertex: `R = +50` mm and `c = 1.0/50.0` mm⁻¹. The second surface is the plane, `c₂ = 0`. Thickness is positive toward +z, `τ = 50` mm. Each of 50, 1, and 1.5 is the nearest fp64 value of that decimal. One centimetre is ten millimetres, so the book's 5 cm is 50 mm.

The pupil is an input disk. Field is 0 degrees, the pupil radius is 10 mm, the pupil plane is −10 mm, and `Py = 1`, so the ray height is `y₀ = 10` mm. The ray is the existing ray: origin `(0, y₀, z_p)`, direction `(0, sin θ, cos θ)` with `θ = 0`, so the direction is `(0, 0, 1)`. The direction is not renormalized. There is no tilt, no decenter, and no finite object.

The performance number is `z_cross`, in mm: the distance from the second vertex to the axis crossing of the outgoing ray. The test recomputes it from the published prescription. It does not obtain the expected value by calling `trace_meridional_two_surfaces`, `intersect_sphere`, or `refract`. The book's paraxial answer row is not that number.

With `μ₁ = n/n′`, `s = √(1 − c² y₀²)`, and `z₀ = −10` mm:

- `z_s = c y₀² / (1 + s)`, `t₁ = z_s − z₀`, `P₁ = (0, y₀, z_s)`, `n̂₁ = (0, −c y₀, s)`;
- `k₁ = 1 − μ₁² c² y₀²`, `M₁ = −c y₀ (√k₁ − μ₁ s)`, `N₁ = μ₁ + s (√k₁ − μ₁ s)`, `d₁′ = (0, M₁, N₁)`;
- transfer `P₀₂ = (0, y₀, z_s − τ)`, direction copied and not renormalized;
- plane, `μ₂ = n′/n″`: `t₂ = (τ − z_s) / N₁`, `P₂ = (0, y₀ + t₂ M₁, 0)`, `k₂ = 1 − μ₂² M₁²`, `M₂ = μ₂ M₁`, `N₂ = √k₂`, `d₂′ = (0, M₂, N₂)`;
- `z_cross = −P₂_y N₂ / M₂`.

This is the VAL-M0-001 axis-parallel form, the VAL-L1-003 transfer, and the VAL-M0-001 plane form, evaluated in the test at the published `c`, `τ`, and indices. The library value of `z_cross` is that same last quotient applied to the library's second-surface point and direction. `z_cross` is not a library field.

## Inputs

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| field_deg | Field angle, passed to the existing trace | degree | scalar | fp64 | no GPU implementation |
| pupil_y | Normalized pupil coordinate Py | 1 | scalar | fp64 | no GPU implementation |
| pupil_radius_mm | Entrance-pupil radius | mm | scalar | fp64 | no GPU implementation |
| pupil_z_mm | Entrance-pupil plane | mm | scalar | fp64 | no GPU implementation |
| curvature | First-surface curvature c | mm⁻¹ | scalar | fp64 | no GPU implementation |
| n, n_prime | Indices before and inside the lens | 1 | scalars | fp64 | no GPU implementation |
| thickness_mm | Vertex thickness τ, positive toward +z | mm | scalar | fp64 | no GPU implementation |
| curvature_2 | Second-surface curvature. The plane is 0 | mm⁻¹ | scalar | fp64 | no GPU implementation |
| n_after | Index after the second surface | 1 | scalar | fp64 | no GPU implementation |

## Outputs

The library return is the existing `TwoSurfaceTrace`. This case adds no field.

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| first | Ray, intersection, and refraction at the curved surface | mm for t and P | one ray | fp64 | no GPU implementation |
| at_second | Transferred origin and copied direction | mm for the origin | one ray | fp64 | no GPU implementation |
| second_intersection | Intersection with the plane | mm for t and P | one ray | fp64 | no GPU implementation |
| second_refraction | Direction after the plane | 1 | one ray | fp64 | no GPU implementation |
| z_cross | Axis crossing from the second vertex, formed in the test | mm | scalar | fp64 | no GPU implementation |

## Precision

The trace is fp64 on the host. No compensated or double-single arithmetic is used. Contraction follows the CPU compiler's default. The test prints that compiler's flags. There are no GPU flags for this case, because this case adds no GPU code. The regression bounds on the absolute differences in [VAL-L5-001](../VALIDATION.md#val-l5-001-published-plano-convex-lens) are the words "to be set by measurement". The accuracy requirement stays unset.

## Tests

[VAL-L5-001](../VALIDATION.md#val-l5-001-published-plano-convex-lens). The test executable contains the closed form above as its own expressions. It does not obtain the expected point, direction, or `z_cross` by calling `trace_meridional_two_surfaces`, `intersect_sphere`, or `refract`.

## Parity

No Metal implementation of this case. No CUDA implementation of this case. No parity test.

## Provenance

PROV-0022 for the prescription. PROV-0023 for the test. The trace is PROV-0013 and PROV-0002. The closed form is written in VAL-L5-001.
