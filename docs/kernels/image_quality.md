# image_quality_meridional

Status: Accepted (test: `l4_image_quality_analytic`)
Roadmap item: [L4](../ROADMAP.md#l4)

Host function. CPU fp64. It is not a GPU kernel. It has no Metal implementation and no CUDA implementation. It does not call `fused_silica_malitson` or `intersect_sphere_dt_dc`. Each pupil coordinate is one call to `trace_meridional_ray`. `intersect_sphere`, `refract`, `meridional_ray_at_infinity`, `trace_meridional_ray`, the fan, the transfer, `trace_sphere`, and the adjoint keep their signatures and their results. A spot diagram here is the computed image-plane coordinates. There is no window.

## Math

The object is at infinity. `field_deg` is passed to `trace_meridional_ray`. The checked fan is field 0. The entrance pupil is the input disk. The axial reference point `(0, 0, z_e)` is an input. It is not an exit pupil solved from that disk.

The paraxial image point of an object at infinity through one spherical surface is `(0, 0, z_i)` with

z_i = n′ / ((n′ − n) c).

The reference sphere is centred at that point. Its radius is the distance from that point to the axial reference point, `|z_i − z_e|`. The image plane is the plane z = z_i. It does not refract.

For each pupil coordinate, `trace_meridional_ray` returns the ray, the intersection, and the refraction. On a miss or on total internal reflection, the status is `not_refracted` and the numeric fields are quiet NaN. Otherwise P is the intersection point, t is the intersection distance from the ray origin on the pupil plane, and d′ is the direction `refract` returned. d′ is not renormalized.

The spot coordinate is the (x, y) of P + s_plane d′ on the image plane. The chief ray of the checked fan meets that plane at the paraxial image point, so the spot origin is that point.

The sphere parameter s solves `|P + s d′ − C|² = R²`, with C the paraxial image point and R the radius above. With A = d′·d′, B = (P − C)·d′, and Cq = |P − C|² − R²,

A s² + 2 B s + Cq = 0.

The path uses the smallest s ≥ 0. If there is none, the status is `no_sphere_hit` and the numeric fields are quiet NaN. Because d′ is the unit direction `refract` returns, s is a geometric length. The optical path is n·t + n′·s.

The chief sample is the first pupil coordinate that compares equal to 0 and is `evaluated`. OPD = OPL(ray) − OPL(chief). Positive OPD means the ray lags the chief ray. The chief sample's OPD is that difference of a value with itself, so it is +0. If no such chief sample is `evaluated`, the OPD of an `evaluated` sample is a quiet NaN.

Geometric MTF at a spatial frequency ξ in radians per mm is

|Σ_j exp(i ξ y_j)| / |Σ_j exp(i · 0 · y_j)|

with y_j the spot y in mm. The divisor is the value of the sum at zero spatial frequency. The zero-frequency value is that divisor divided by itself, so it is 1.

FFT MTF uses the same samples. λ_mm = wavelength_um × 10^−3. The pupil amplitude is

p_j = exp(−i 2π OPD_j / λ_mm).

Positive OPD, a lag, is a negative phase. With sample index n in pupil order and N the number of pupil samples,

X_k = Σ_n p_n exp(+i 2π k n / N),

PSF_k = |X_k|²,

MTF_q = |Σ_k PSF_k exp(+i 2π q k / N)| / Σ_k PSF_k.

k runs from 0 through N − 1. The sums are a direct discrete Fourier transform. No FFT library is called. The zero-frequency divisor is the sum of the PSF samples. The value at q = 0 is that divisor divided by itself, so it is 1.

The function returns false, and writes nothing, when `samples` and `pupil_y` differ in length, when `geo_mtf` and `geo_frequency_per_mm` differ in length, or when `fft_mtf` and `fft_bin` differ in length. π is `std::numbers::pi_v<double>`. The complex sums use `std::complex<double>`.

## Inputs

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| field_deg | Field angle, passed to the fan | degree | scalar | fp64 | no GPU implementation |
| pupil_y | Normalized pupil coordinates, in order | 1 | N | fp64 | no GPU implementation |
| pupil_radius_mm | Entrance-pupil radius | mm | scalar | fp64 | no GPU implementation |
| pupil_z_mm | Entrance-pupil plane | mm | scalar | fp64 | no GPU implementation |
| curvature | Surface curvature c | mm⁻¹ | scalar | fp64 | no GPU implementation |
| n, n_prime | Indices, constant on this trace | 1 | scalars | fp64 | no GPU implementation |
| reference_z_mm | Axial reference point z_e | mm | scalar | fp64 | no GPU implementation |
| wavelength_um | Wavelength for the pupil phase only | µm | scalar | fp64 | no GPU implementation |
| geo_frequency_per_mm | Geometric-MTF frequencies ξ | rad/mm | one per geo_mtf | fp64 | no GPU implementation |
| fft_bin | FFT-MTF bins q | 1 | one per fft_mtf | int | no GPU implementation |

## Outputs

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| status | `evaluated`, `not_refracted`, or `no_sphere_hit` | — | one per pupil coordinate | the enum | no GPU implementation |
| spot_x_mm, spot_y_mm | Image-plane coordinates, or quiet NaN | mm | one per pupil coordinate | fp64 | no GPU implementation |
| opd_mm | OPD, or quiet NaN. The chief sample is +0 | mm | one per pupil coordinate | fp64 | no GPU implementation |
| geo_mtf | Geometric MTF | 1 | one per frequency | fp64 | no GPU implementation |
| fft_mtf | FFT MTF from the direct sum | 1 | one per bin | fp64 | no GPU implementation |
| z_image_mm | Paraxial image z_i | mm | scalar | fp64 | no GPU implementation |
| radius_mm | Reference-sphere radius | mm | scalar | fp64 | no GPU implementation |

## Precision

The function is fp64 on the host. No compensated or double-single arithmetic is used. Contraction follows the CPU compiler's default. The test prints that compiler's flags. There are no GPU flags, because there is no GPU code. The regression bounds on the absolute differences in [VAL-L4-001](../VALIDATION.md#val-l4-001-meridional-image-quality) are the words "to be set by measurement". The accuracy requirement stays unset.

## Tests

[VAL-L4-001](../VALIDATION.md#val-l4-001-meridional-image-quality). The test executable contains the paraxial quotient, the axis-parallel closed form, the plane, the sphere, and both sums as its own expressions. It does not obtain `z_formula`, the spot, the OPD, or either `mtf_formula` by calling `image_quality_meridional`.

[VAL-L8-001](../VALIDATION.md#val-l8-001-real-time-spot-image). The test `l8_spot_viewer` draws the current spots into a 32 by 32 image for two frames. The image is a byte array in the test. There is no window.

## Parity

No Metal implementation. No CUDA implementation. No parity test.

## Provenance

PROV-0020 for the reference-sphere centre and radius. PROV-0021 for the host function. The trace is PROV-0002. The OPD sign is the Decided row in [NUMERICS.md](../NUMERICS.md). [ADR-0004](../adr/0004-reference-sphere-and-mtf.md) records the axial reference point, the phase, and the two sums. PROV-0026 for the viewer and VAL-L8-001.
