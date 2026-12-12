# Clean-room policy

This is a constitution document. It changes rarely, and only with the maintainer. Any exception to it requires the maintainer's prior approval and a provenance-log entry.

## Policy

Everything in this repository (code, data, reference values and documentation) comes from published physics and mathematics, public patents, openly licensed data or code whose license is compatible with Apache-2.0, or original work. Every external source that shapes content is recorded in the provenance log below before or in the same commit as the content it shaped. When the source of a fact cannot be named, the fact does not go in.

No glass catalog or dispersion data is in scope through M1. The only materials are air (n = 1 exactly) and media with a constant real refractive index; see [NUMERICS.md](NUMERICS.md). Any dispersion data needs a license entry in the provenance log before it enters the repository (roadmap item [L2](ROADMAP.md#later)).

## Allowed sources

- [ ] Published textbooks, journal papers and conference papers, used for physics and mathematics, and cited.
- [ ] Public patents, cited by number only after the number has been checked against the issuing office's public record.
- [ ] Openly licensed code or data, with a license compatible with Apache-2.0 recorded in the provenance log, and attribution kept as the license requires.
- [ ] Public standards and public vendor documentation, used for toolchain and API facts, with URL and access date.
- [ ] Original derivations, written down in the repository (for example, the closed forms in [VALIDATION.md](VALIDATION.md)).

## Forbidden sources

- [ ] Proprietary software, including its output: no reference values, test data or designs produced by a proprietary optical-design program.
- [ ] Proprietary vendor file formats and proprietary material catalogs.
- [ ] Any material from a current or past employer of any contributor: code, documents, data, designs, internal methods, or recollection of them.
- [ ] Non-public documents of any kind, including leaked or NDA material.
- [ ] Code or data with no license, an unclear license, or a license incompatible with Apache-2.0.
- [ ] The source code of other optical-design or differentiable-optics engines, consulted while implementing the corresponding component here. Their published papers and documentation are allowed sources and are cited.

## Contributor check

Before a commit that adds content from outside the contributor's own head, confirm that each source is on the allowed list, that none is on the forbidden list, and that the provenance log has its entry. If any of the three fails, do not commit; ask the maintainer.

## Provenance log

One row per external source or original derivation that shapes repository content. Rows are appended, never rewritten. A correction is a new row that names the row it supersedes.

| ID | Date | Content affected | Source (citation or URL) | License or status | How used |
|---|---|---|---|---|---|
| PROV-0001 | 2026-12-11 | `LICENSE` | Apache License 2.0 text, https://www.apache.org/licenses/LICENSE-2.0 | Apache-2.0 | Verbatim license text. |
| PROV-0002 | 2026-12-11 | [VALIDATION.md](VALIDATION.md) VAL-M0-001 definitions and closed forms | Derived in VALIDATION.md from the implicit sphere equation and Snell's law (continuity of the tangential component of n·d). Both are standard published physics; the derivation steps and special cases are written out there. | Original work, Apache-2.0 | Expected values for the M0 test. |
| PROV-0003 | 2026-12-11 | [ADR-0001](adr/0001-language-and-build.md) toolchain facts | CMake 4.5 documentation, Kitware/CMake sources at tags v3.20.3 and v3.20.4, the CMake 3.20.4 release announcement, and the Microsoft C++ Team Blog post on `/std:c++20`; URLs listed in ADR-0001 | Public vendor documentation | Minimum CMake version and C++20 flag behavior. |
| PROV-0004 | 2026-12-12 | [ADR-0002](adr/0002-gpu-backends.md) | Metal Shading Language Specification 4.1, https://developer.apple.com/metal/Metal-Shading-Language-Specification.pdf (accessed 2026-12-12), sections 1.5, 1.6.3, and 2.1 | Public vendor documentation | Metal is a C++ dialect, has no `double` type, and fast math is the default. |
| PROV-0005 | 2026-12-12 | [ADR-0002](adr/0002-gpu-backends.md) | Metal Feature Set Tables, document date 2026-10-23, https://developer.apple.com/metal/Metal-Feature-Set-Tables.pdf (accessed 2026-12-12) | Public vendor documentation | M5-series is Apple GPU family Apple10. |
| PROV-0006 | 2026-12-12 | [ADR-0002](adr/0002-gpu-backends.md) | NVIDIA Ada GPU Architecture whitepaper, AD102 note, https://images.nvidia.com/aem-dam/Solutions/geforce/ada/nvidia-ada-gpu-architecture.pdf (accessed 2026-12-12) | Public vendor documentation | RTX 4090 fp64 throughput is 1/64 of fp32. |
| PROV-0007 | 2026-12-12 | [ADR-0002](adr/0002-gpu-backends.md) | CUDA Programming Guide, intro to CUDA C++ and C++ language support, https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/intro-to-cuda-cpp.html and https://docs.nvidia.com/cuda/cuda-programming-guide/05-appendices/cpp-language-support.html ; nvcc 13.5 options 4.2.7.7–4.2.7.11, https://docs.nvidia.com/cuda/cuda-compiler-driver-nvcc/index.html (accessed 2026-12-12) | Public vendor documentation | CUDA is C++ plus extensions. The fp32 flags and their defaults. |
| PROV-0008 | 2026-12-12 | [ADR-0002](adr/0002-gpu-backends.md) | CMake documentation for `enable_language`, `CheckLanguage`, `CUDA_ARCHITECTURES`, and CMP0104, https://cmake.org/cmake/help/latest/command/enable_language.html (accessed 2026-12-12) | Public vendor documentation | Optional CUDA and Objective-C++ languages, and `native` architectures since 3.24. |
| PROV-0009 | 2026-12-12 | [ADR-0002](adr/0002-gpu-backends.md) | Metal Programming Guide, "Using Command Line Utilities to Build a Library", https://developer.apple.com/library/archive/documentation/Miscellaneous/Conceptual/MetalProgrammingGuide/Dev-Technique/Dev-Technique.html (accessed 2026-12-12) | Public vendor documentation | Offline `metal` compile and `metallib` link. |
| PROV-0010 | 2026-12-12 | [trace_sphere](kernels/trace_sphere.md) and `src/metal/trace_sphere.metal` | The algebra is PROV-0002. The Metal language and floating-point flags are PROV-0004. The compiler commands are PROV-0009. | Original work, using those public documents | fp32 trace of the VAL-M0-001 algebra on Metal. |
| PROV-0011 | 2026-12-12 | `src/cuda/trace_sphere.cu` | The algebra is PROV-0002. The CUDA language and floating-point flags are PROV-0007. | Original work, using those public documents | fp32 trace of the VAL-M0-001 algebra on CUDA. |
| PROV-0012 | 2026-12-12 | [VAL-L1-001](VALIDATION.md#val-l1-001-meridional-fan-through-one-surface) and `src/fan.cpp` | The field, pupil and angle-sign conventions in [NUMERICS.md](NUMERICS.md). The direction of an object at infinity is (0, sin θ, cos θ). The trace is PROV-0002. | Original work | The meridional fan's ray. The pupil disk is an input. |
| PROV-0013 | 2026-12-12 | [VAL-L1-003](VALIDATION.md#val-l1-003-one-ray-through-two-surfaces) and `src/transfer.cpp` | The thickness sign and the per-surface local frame in [NUMERICS.md](NUMERICS.md). The ray is PROV-0012. The trace is PROV-0002. | Original work | The transfer of one meridional ray to the next vertex. The pupil stays an input. No tilt. |
| PROV-0014 | 2026-12-12 | [VAL-L1-004](VALIDATION.md#val-l1-004-meridional-fan-through-two-surfaces) and `trace_meridional_fan_two_surfaces` | The fan is PROV-0012. The transfer is PROV-0013. | Original work | The VAL-L1-001 samples traced through the VAL-L1-003 surfaces. |

Template row:

```
| PROV-NNNN | YYYY-MM-DD | file and section | full citation, patent number, or URL with access date | license, or "original work" | what was taken and how it was transformed |
```
