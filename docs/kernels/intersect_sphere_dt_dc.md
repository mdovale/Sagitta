# intersect_sphere_dt_dc

Status: Accepted (test: `l3_sphere_dt_dc_analytic`)
Roadmap item: [L3](../ROADMAP.md#l3)

Host function. CPU fp64. It is not a GPU kernel. It has no Metal implementation and no CUDA implementation. It does not call `refract`, the fan, the transfer, or `fused_silica_malitson`. `intersect_sphere`, `refract`, the fan, the transfer, and `trace_sphere` keep their signatures and their results.

## Math

The traced quantity is the intersection distance `t` in mm. The system parameter is the curvature `c` in mm⁻¹. The partial `dt/dc` is in mm².

The forward intermediates are the ones `intersect_sphere` computes. With P₀ the ray origin and d the ray direction, used as given and not renormalized:

F(P₀) = c (P₀ · P₀) − 2 z₀

B = d_z − c (P₀ · d)

Δ = B² − c F(P₀)

q = B + sgn(B) √Δ, with sgn(0) = +1

The roots are F(P₀)/q, when q ≠ 0, and q/c, when c ≠ 0. The selected root is the smallest t > 0 on the vertex hemisphere 1 − c z > 0, the same rule as `intersect_sphere`. No such root is a miss. On a miss, `dt_dc` is a quiet NaN.

The value is the reverse-mode adjoint of the selected root. The incoming seed on `t` is 1. The incoming seeds on the intersection point and the normal are 0. The sweep carries that seed back through the selected expression, q, √Δ, Δ, B, and F(P₀), and accumulates the coefficient of `c`. The comparisons that select the root are locally constant on the checked sample, so the sweep differentiates the selected expression. On VAL-M0-001 sub-case A that expression is F(P₀)/q.

## Inputs

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| curvature | Surface curvature c | mm⁻¹ | scalar | fp64 | no GPU implementation |
| origin | Ray origin P₀ | mm | 3-vector | fp64 | no GPU implementation |
| direction | Ray direction d, used as given | 1 | 3-vector | fp64 | no GPU implementation |

## Outputs

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| status | `hit` or `miss` | — | scalar | the enum | no GPU implementation |
| dt_dc | ∂t/∂c, or a quiet NaN on a miss | mm² | scalar | fp64 | no GPU implementation |

## Precision

The function is fp64 on the host. No compensated or double-single arithmetic is used. Contraction follows the CPU compiler's default. The test prints that compiler's flags. There are no GPU flags, because there is no GPU code. The regression bounds on `|dt_dc − dt_formula|` and `|dt_dc − dt_diff|` are the words "to be set by measurement". The accuracy requirement stays unset.

## Tests

[VAL-L3-001](../VALIDATION.md#val-l3-001-partial-of-intersection-distance-with-respect-to-curvature). The test executable contains `y₀² / (s (1 + s))` as its own expression. It does not obtain `dt_formula` by calling `intersect_sphere_dt_dc`. `dt_diff` is the central quotient of `intersect_sphere` at `h = c · 2^(−16)`.

The probe `l3_sphere_dt_dc_experiment` calls this function. Its acceptance is the kill criterion in [VALIDATION.md](../VALIDATION.md#probe-l3_sphere_dt_dc_experiment).

## Parity

No Metal implementation. No CUDA implementation. No parity test.

## Provenance

PROV-0018 for the reverse sweep. PROV-0019 for the host function. The intersection algebra is PROV-0002.
