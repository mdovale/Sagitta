# fused_silica_malitson

Status: Accepted (test: `l2_fused_silica_sellmeier_analytic`)
Roadmap item: [L2](../ROADMAP.md#l2)

Host function. CPU fp64. It is not a GPU kernel. It has no Metal implementation and no CUDA implementation. It does not call `intersect_sphere`, `refract`, the fan, or the transfer. Those functions keep a constant index. This milestone does not call `fused_silica_malitson` from the trace.

## Math

Wavelength λ is in micrometres. The real index is formula 1, "Sellmeier (preferred)", from PROV-0015, with the seven coefficients of PROV-0016 in file order. There is no eighth coefficient. Temperature is not an argument. The condition is the data file's temperature 293, comment "Fused silica, 20 °C".

n² − 1 = C1 + C2 λ² / (λ² − C3²) + C4 λ² / (λ² − C5²) + C6 λ² / (λ² − C7²)

n = +√(n²)

C1 = 0, C2 = 0.6961663, C3 = 0.0684043, C4 = 0.4079426, C5 = 0.1162414, C6 = 0.8974794, C7 = 9.896161.

Each decimal stored in the function is the nearest fp64 value of that decimal text.

The data file lists the range ends and does not say whether they are included. [VAL-L2-001](../VALIDATION.md#val-l2-001-fused-silica-sellmeier-index) includes them. For a finite wavelength, `evaluated` means 0.21 ≤ λ ≤ 6.7. `out_of_range` means λ < 0.21 or λ > 6.7. A non-finite wavelength is `out_of_range`. On `out_of_range`, n is NaN. On `evaluated`, n is finite and greater than 0.

## Inputs

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| wavelength_um | Wavelength | µm | scalar | fp64 | no GPU implementation |

## Outputs

| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
|---|---|---|---|---|---|
| status | `evaluated` or `out_of_range` | — | scalar | the enum | no GPU implementation |
| n | Real refractive index, or NaN | 1 | scalar | fp64 | no GPU implementation |

## Precision

The function is fp64 on the host. No compensated or double-single arithmetic is used. Contraction follows the CPU compiler's default. The test prints that compiler's flags. There are no GPU flags, because there is no GPU code. The regression bound on `|n − n_formula|` is the words "to be set by measurement". The accuracy requirement stays unset.

## Tests

[VAL-L2-001](../VALIDATION.md#val-l2-001-fused-silica-sellmeier-index). The test executable contains formula 1 as its own expression. It does not obtain `n_formula` by calling `fused_silica_malitson`.

## Parity

No Metal implementation. No CUDA implementation. No parity test.

## Provenance

PROV-0015 for formula 1. PROV-0016 for the coefficients, the range, and the condition. PROV-0017 for the host function.
