# Benchmarking

This page states the rule for any performance statement in this repository. The L7 workload is the existing single-ray `trace_sphere` kernel, launched one ray at a time and recorded in the [VAL-L7-001](../artifacts/VAL-L7-001/2026-12-18_65a8408/README.md) artifact; this page defines no performance model. The performance report is the [VAL-L7-001](../artifacts/VAL-L7-001/2026-12-18_65a8408/README.md) artifact for each backend, and a sentence outside that artifact cites it and states no number.

## Rule

A statement about speed, throughput, latency, memory use or scaling appears in this repository only if it cites a benchmark artifact that meets every requirement below. A statement without one is removed, not qualified.

## Required artifact

Every benchmark artifact records:

1. **Hardware**: CPU and GPU model, memory size, and the power or performance mode if the platform has one.
2. **Software**: OS and version, compiler and version, GPU driver or runtime version where a GPU is used, build type, and compiler flags.
3. **Commit**: the full hash of the commit that was measured, with a clean working tree. A measurement of a dirty tree is not an artifact.
4. **Command**: the exact command line that produced the output, runnable from a fresh checkout of that commit.
5. **Raw output**: the unedited output of that command, stored with the artifact. Summaries and plots are derived from it and cite it.
6. **Warmup**: the number of warmup iterations excluded from timing, and why that number is enough.
7. **Variance**: the number of timed repetitions and the spread of the results (at least minimum, median and maximum). A single run is not a result.
8. **Correctness**: the named test that checks the benchmarked computation, and its result on the same commit and hardware. A fast wrong answer is not a result.

## No cherry-picking

- Report every configuration that was run for a comparison, not only the favorable ones.
- Do not discard runs without recording which ones were discarded and why.
- Compare backends only on the same commit, at the same problem size, with each backend's correctness test passing.
- A regression is reported the same way as an improvement.

## Comparisons

A comparison between two artifacts states every difference between them in hardware, software, commit and command. If more than one of those differs, the comparison says that the effect cannot be attributed to any single one of them.
