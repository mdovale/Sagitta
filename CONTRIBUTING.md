# Contributing

This document is part of the project's constitution and changes only with the maintainer. Units, coordinates and sign conventions are in [docs/NUMERICS.md](docs/NUMERICS.md). The source policy is in [docs/CLEAN_ROOM.md](docs/CLEAN_ROOM.md).

## Commits

- Use [Conventional Commits](https://www.conventionalcommits.org/): `feat:`, `fix:`, `docs:`, `test:`, `build:`, `refactor:`, `chore:`.
- One logical change per commit. Public documentation that a change contradicts is updated in the same commit (see [Supremacy](#supremacy)).
- Do not push unless the maintainer has asked.
- Continuous integration: planned. It is not yet designed.

## Definition of done

Development uses coding agents. A change is done when the named test passes and the author has reviewed the diff.

In full, all of the following hold:

1. The named test that covers it passes. For a documentation-only change, the existing tests still pass.
2. The author has reviewed the diff.
3. A gradcheck passes, where the change touches gradients.
4. Cross-backend parity is reported, where a second backend exists.
5. Public documentation is updated in the same commit.

## Verification

- Never loosen a tolerance, skip a test, or edit reference data to make something pass.
- Tolerances stay `unset` until a measurement sets them, with a rationale. After that, loosening one requires the maintainer.
- No speed claim without a benchmark artifact ([docs/BENCHMARKING.md](docs/BENCHMARKING.md)).
- Gradients need a gradcheck.
- GPU results are compared against the CPU fp64 reference. The error is reported, not tuned away.
- Every test is specified as a validation case in [docs/VALIDATION.md](docs/VALIDATION.md), no later than the commit that adds the test. Test code that disagrees with its case is a bug in the code. Changing a case's inputs or expected values requires the maintainer.
- A TODO or TBD in public text carries an id that resolves to an ADR or a roadmap item.

## Supremacy

Tests and measured artifacts override ADRs. ADRs override architecture prose. Constitution documents (`docs/NUMERICS.md`, `docs/CLEAN_ROOM.md`, the operating principles in `README.md`, this file, and `LICENSE`) are outside that chain: a conflict with one of them is resolved by asking the maintainer, never by rewriting either side in the same commit. When a change contradicts architecture prose or an ADR, update it in the same commit or stamp the contradicted section `stale-as-of <date> by <test or ADR id>`, or `stale-as-of <parent-commit-hash>`. Details: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md#supremacy).

## Decisions

Architecture decisions are recorded in [docs/adr/](docs/adr/0000-template.md). An ADR is written only when work cannot proceed without the choice, or to reverse an Accepted ADR. Accepted requires a named test. New dependencies, public API changes, loosening a tolerance, and clean-room exceptions require the maintainer's approval first.
