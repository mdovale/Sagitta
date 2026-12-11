# Kernel spec template

Copy this page to `docs/kernels/<kernel-name>.md` in the same commit as the first code that implements the kernel. One page per kernel. The page is the single written spec that both backend implementations follow (see invariant 7 in [ARCHITECTURE.md](../ARCHITECTURE.md#invariants)). Units, coordinates and signs follow [NUMERICS.md](../NUMERICS.md); this page does not redefine them.

```
# <kernel-name>

Status: Proposed | Accepted (test: <name>)
Roadmap item: <id>

## Math
<The computation, as equations. Every symbol defined. Branches and status codes
(for example miss, total internal reflection) stated with their exact conditions.>

## Inputs
| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |
<GPU precision is `unset` until a measurement sets it.>

## Outputs
| Name | Meaning | Unit | Shape | Precision on reference | Precision on GPU |

## Precision
<Which quantities may lose accuracy in fp32 and why. Any compensated or
double-single arithmetic, with the named test that justifies it. Floating-point
compiler semantics assumed (for example, contraction allowed or forbidden).>

## Tests
<Named tests in VALIDATION.md that check this kernel against closed forms or the
CPU fp64 reference.>

## Parity
| Backend | Parity test | Error vs reference (per output) | Tolerance | Artifact |
| Metal | <name> | not yet measured | unset | — |
| CUDA  | <name> | not yet measured | unset | — |

## Provenance
<CLEAN_ROOM.md provenance-log ids for every external source behind the math.>
```
