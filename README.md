# Glass

Goal: a differentiable, GPU-native optical simulation engine and lens optimizer, with hand-written Metal and CUDA backends behind one abstraction, checked against a CPU fp64 reference.

## Status

Pre-M0. The repository contains documentation, a specification for one analytic test and one cross-backend parity check, and a CMake build with the fp64 ray–sphere intersection. The M0 test checks the intersection against closed-form values; refraction is not implemented yet. Nothing has been measured, and no claim about correctness or speed is made. The current milestone is [M0](docs/ROADMAP.md#m0): one meridional ray through one spherical surface on the CPU in fp64, checked against closed-form values.

## Why

Ray tracing contains steps that lose precision through cancellation, and the GPU backends are expected to compute at least some quantities in fp32. This project builds an optical engine in which each GPU result is compared against a CPU fp64 reference and the error is published, one validated step at a time.

## Operating principles

These principles are part of the project's constitution and change only with the maintainer.

1. **Verifiable correctness.** Every claim about correctness, gradients or speed maps to a named test or benchmark. Validation cases are specified in [docs/VALIDATION.md](docs/VALIDATION.md) before results exist.
2. **Honest benchmarks.** No performance claim without a benchmark artifact: hardware, commit hash, command and raw output ([docs/BENCHMARKING.md](docs/BENCHMARKING.md)).
3. **Precision is measured.** GPU precision choices start `unset` and are set by measurement against the CPU fp64 reference. Errors are reported, not tuned away ([docs/NUMERICS.md](docs/NUMERICS.md)).
4. **Clean architecture.** One written kernel spec, two hand-written implementations (Metal and CUDA), and a parity test per kernel. No machine-learning framework in the runtime ([docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)).
5. **Reproducibility.** Every result is tied to a commit, a command and a machine.
6. **Clean room.** Only published physics, public patents, openly licensed material and original work ([docs/CLEAN_ROOM.md](docs/CLEAN_ROOM.md)).

## Non-goals

- An OpticStudio clone.
- CAD import or export.
- Tolerancing workflows.
- Stray-light or coating analysis.
- GUI-heavy workflows.

## Quickstart (planned)

Planned. The M0 test builds and runs, but it checks only the intersection until refraction and the full error report land.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release            # planned
cmake --build build --config Release                       # planned
ctest --test-dir build -C Release --output-on-failure      # planned
```

## Results

| Check | Error vs reference | Tolerance | Hardware | Commit |
|---|---|---|---|---|
| M0 analytic test, `m0_sphere_snell_analytic` ([VAL-M0-001](docs/VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index)) | not yet measured | not yet measured | not yet measured | not yet measured |
| M1 parity check, `m1_sphere_snell_parity_metal` and `m1_sphere_snell_parity_cuda` ([VAL-M1-001](docs/VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001)) | not yet measured | not yet measured | not yet measured | not yet measured |

## Documentation

- [docs/ROADMAP.md](docs/ROADMAP.md): milestones and exit criteria.
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): what M0 builds, its invariants, and its risks.
- [docs/NUMERICS.md](docs/NUMERICS.md): units, coordinates, sign conventions, and precision policy.
- [docs/VALIDATION.md](docs/VALIDATION.md): test specifications.
- [docs/BENCHMARKING.md](docs/BENCHMARKING.md): the rule for performance claims.
- [docs/CLEAN_ROOM.md](docs/CLEAN_ROOM.md): source policy and provenance log.
- [docs/kernels/](docs/kernels/TEMPLATE.md): kernel specs, one per kernel, starting with M1.
- [docs/adr/](docs/adr/0000-template.md): architecture decision records.
- [CONTRIBUTING.md](CONTRIBUTING.md): conventions and definition of done.

## License

Apache-2.0. See [LICENSE](LICENSE).
