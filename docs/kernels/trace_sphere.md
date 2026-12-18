# trace_sphere

Status: Accepted (tests: `m1_sphere_snell_parity_metal`, `m1_sphere_snell_parity_cuda`)
Roadmap item: [M1](../ROADMAP.md#m1)

One kernel performs the whole VAL-M0-001 trace: intersection, then refraction on a hit. A second kernel would hand the normal back to the host between the two steps and add a rounding boundary the reference does not have. [VAL-M1-001](../VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001) is the parity test for this kernel on each backend. The build is [ADR-0002](../adr/0002-gpu-backends.md).

## Math

The algebra is the reference implementation of [VAL-M0-001](../VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index), evaluated in fp32. Symbols keep the meanings they have there. The kernel does not renormalize `d`.

Intersection solves `c·t² − 2B·t + F(P₀) = 0` with `B = N − c·(P₀·d)`. The roots are `F(P₀)/q` and, when `c ≠ 0`, `q/c`, where `q = B + sgn(B)·√(B² − c·F(P₀))` and `sgn(0) = +1`. The hit is the smallest root with `t > 0` and `1 − c·z(t) > 0`. No such root is a miss. This is the cancellation-free form from VAL-M0-001.

On a hit, `n̂(P) = (−c·x, −c·y, 1 − c·z)`. With `μ = n/n′` and `cos I = d·n̂`, `k = 1 − μ²(1 − cos²I)`. `k < 0` is total internal reflection and produces no `d′`. Otherwise `d′ = μ·d + (sgn(cos I)·√k − μ·cos I)·n̂`, with `sgn(0) = +1`.

## Inputs

Each fp64 scalar of a VAL-M0-001 sub-case is converted with `sagitta::round_to_fp32` (`static_cast<float>`, IEEE-754 roundTiesToEven at the default rounding mode) before the launch. The CPU reference is called with the original fp64 inputs, not with those values promoted back. Input rounding is part of the reported error. The direction is not renormalized after conversion.

Residuals are not kernel inputs.

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| c | Surface curvature | mm⁻¹ | scalar | fp64 | fp32 in the kernel; policy unset |
| P₀ | Ray start | mm | 3 | fp64 | fp32 in the kernel; policy unset |
| d | Unit direction, used as given | 1 | 3 | fp64 | fp32 in the kernel; policy unset |
| n, n′ | Incident and transmitted index | 1 | scalar | fp64 | fp32 in the kernel; policy unset |

## Outputs

The device returns only the traced quantities. It does not compute residuals. The host promotes each returned fp32 value to fp64, which is exact, and evaluates every VAL-M0-001 residual in fp64 from those outputs and from the fp32 inputs promoted back. Comparison against the reference uses the reference outputs.

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| status | refracted, total internal reflection, or miss | — | scalar | the reference enum | the same three codes |
| t | Intersection distance | mm | scalar | fp64 | fp32 in the kernel; policy unset |
| P | Intersection point | mm | 3 | fp64 | fp32 in the kernel; policy unset |
| n̂ | Unit normal | 1 | 3 | fp64 | fp32 in the kernel; policy unset |
| d′ | Refracted unit direction | 1 | 3 | fp64 | fp32 in the kernel; policy unset |

On a miss the host stores NaN for t, P, n̂, and d′. On total internal reflection it stores NaN for d′. Those fields are not printed.

## Precision

fp32 loses the cancellation the reference avoids only partly: sub-case G has `c = 10⁻⁸ mm⁻¹`, and products of that curvature with lengths near 10 mm sit near an ulp of those lengths. Contraction into fused multiply-add is allowed, so a result can differ from a non-contracted fp32 evaluation. No compensated or double-single arithmetic is used. The NUMERICS axes for GPU precision, accuracy, and the error budget stay `unset`.

Floating-point flags, passed explicitly:

- Metal: `-fno-fast-math -ffp-contract=on`. Fast math is the Metal default and would leave NaN and Inf undefined and select the fast math functions. `-fno-fast-math` selects the precise functions. Contraction stays on, which is what Metal's safe mode sets, and it matches the CPU compilers' default contraction.
- CUDA: `--ftz=false --prec-div=true --prec-sqrt=true --fmad=true`. These are nvcc's documented defaults: denormals preserved, IEEE division, IEEE square root, contraction on. `--use_fast_math` is not passed.

## Tests

[VAL-M1-001](../VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001). The reference values are the outputs of `intersect_sphere` and `refract` on the original fp64 sub-cases. The test fails on a missing sub-case, a status mismatch, a non-finite printed value, or a value above its tolerance.

[VAL-L1-002](../VALIDATION.md#val-l1-002-fan-parity-for-val-l1-001) reuses this kernel for the four VAL-L1-001 fan samples, one launch per sample. The CPU fan builds the ray. Measured at `213e1d0` ([artifact](../../artifacts/VAL-L1-002/2026-12-12_213e1d0/README.md)). The tolerance is set in VAL-L1-002.

[VAL-L1-005](../VALIDATION.md#val-l1-005-fan-parity-for-val-l1-004) reuses this kernel for the VAL-L1-004 fan, one launch per surface. The host transfers the GPU hit to the next vertex between the two launches. Measured at `213e1d0` ([artifact](../../artifacts/VAL-L1-005/2026-12-12_213e1d0/README.md)). The tolerance is set in VAL-L1-002.

[VAL-L7-001](../VALIDATION.md#val-l7-001-one-ray-trace_sphere-launch-timing) times this existing kernel one ray at a time. Each repetition calls the existing launch seven times, in the VAL-M0-001 order A through G. The host interval includes the wait the existing function already performs. The test does not change the kernel. The elapsed tick count stays the words "to be set by measurement".

## Parity

| Backend | Parity test | Error vs reference (per output) | Tolerance | Artifact |
|---|---|---|---|---|
| Metal | `m1_sphere_snell_parity_metal` | measured | set in VAL-M1-001 | [2026-12-12_47a4f99](../../artifacts/VAL-M1-001/2026-12-12_47a4f99/README.md) |
| CUDA | `m1_sphere_snell_parity_cuda` | measured | set in VAL-M1-001 | [2026-12-12_47a4f99](../../artifacts/VAL-M1-001/2026-12-12_47a4f99/README.md) |
| Metal | `l1_meridional_fan_parity_metal` | measured | set in VAL-L1-002 | [2026-12-12_213e1d0](../../artifacts/VAL-L1-002/2026-12-12_213e1d0/README.md) |
| CUDA | `l1_meridional_fan_parity_cuda` | measured | set in VAL-L1-002 | [2026-12-12_213e1d0](../../artifacts/VAL-L1-002/2026-12-12_213e1d0/README.md) |
| Metal | `l1_two_surface_fan_parity_metal` | measured | set in VAL-L1-002 | [2026-12-12_213e1d0](../../artifacts/VAL-L1-005/2026-12-12_213e1d0/README.md) |
| CUDA | `l1_two_surface_fan_parity_cuda` | measured | set in VAL-L1-002 | [2026-12-12_213e1d0](../../artifacts/VAL-L1-005/2026-12-12_213e1d0/README.md) |

## Provenance

PROV-0002 for the algebra. PROV-0004 for the Metal language, the absence of `double`, and the fast-math flags. PROV-0007 for the CUDA flags. PROV-0009 for the `metal` and `metallib` commands. PROV-0010 records this page and the Metal kernel. PROV-0011 records the CUDA kernel.
