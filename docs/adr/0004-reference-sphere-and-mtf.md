# ADR-0004: Reference sphere and MTF sums

- Status: Accepted (test: `l4_image_quality_analytic`).
- Date: 2026-12-17
- Roadmap item: [L4](../ROADMAP.md#l4)

## Context

L4 asks for a spot diagram, a wavefront, a geometric MTF, and an FFT MTF. The forward trace already exists. The OPD sign is already Decided. The reference sphere and the MTF normalization were Deferred until this milestone. The products cannot be computed until the centre, the radius, the phase, and the two sums are chosen. No FFT library is a dependency of the reference.

## Decision

1. The host function is `image_quality_meridional` in `include/sagitta/image_quality.hpp`. It is CPU fp64. It is not a GPU kernel. It has no Metal implementation and no CUDA implementation. Each pupil coordinate is one call to `trace_meridional_ray`. The image plane does not refract.
2. The reference sphere is centred at the paraxial image point (0, 0, n′/((n′−n)c)) of an object at infinity through one spherical surface. Its radius is the distance from that point to an axial reference point in image space. That point is an input. It is not an exit pupil solved from the entrance-pupil disk.
3. The pupil phase is exp(−i 2π OPD / λ_mm), with λ_mm = wavelength_um × 10^−3. Positive OPD, a lag, is a negative phase. Geometric MTF and FFT MTF are the sums in [image_quality](../kernels/image_quality.md). Each is divided by its value at zero spatial frequency, so that value is 1. The FFT sum is a direct discrete Fourier transform. No FFT library is called.

Not decided here: an exit pupil, an off-axis field, a second surface, a GPU transform, or a numeric tolerance. The regression bounds stay the words "to be set by measurement". The accuracy requirement stays unset.

## Evaluation criteria

- **The forward trace already exists.** `trace_meridional_ray` stays as it is. The new function calls it once per pupil coordinate and does not replace it.
- **The sphere is an input reference, not a solved pupil.** The centre is the paraxial image point. The radius uses the axial reference point the caller passes.
- **No new dependency.** The sums use `std::complex<double>` and `std::numbers::pi_v<double>`, which are the C++20 library already required by [ADR-0001](0001-language-and-build.md). An FFT library is not required.

## Consequences

- [VAL-L4-001](../VALIDATION.md#val-l4-001-meridional-image-quality) locks the four products on one field-0 fan. The chief OPD is 0 and both zero-frequency MTF values are 1.
- A later measurement may replace the words "to be set by measurement" with a bound. This ADR does not set that bound.
- Revisit this ADR if a later milestone needs an exit pupil solved from a stop, a field other than 0, or a second refracting surface.

## Evidence

- The sphere geometry: PROV-0020 in [CLEAN_ROOM.md](../CLEAN_ROOM.md#provenance-log). The host function: PROV-0021. The trace is PROV-0002.
- Acceptance: `l4_image_quality_analytic`.
