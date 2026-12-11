# VAL-M0-001 measurement, 2026-12-11

First measurement of `m0_sphere_snell_analytic` ([VAL-M0-001](../../../docs/VALIDATION.md#val-m0-001-spherical-intersection-and-refraction-at-constant-index)). The tolerance was `unset` when this was measured. The files next to this page are unedited: each `.txt` is the test's standard output, and each `.build.log` is the combined output of the build command.

## Commit

- Full hash: `523b8c2c96e5b3cfa1161501148b45eca37a7a972af9c5052ba3c6a6dd47c3fa`
- Working tree: clean. `git status --porcelain` printed nothing before and after each run. `build/` is ignored.

## Hardware

- Apple M5 Ultra (`hw.model` Mac17,15), 30 logical CPUs (`hw.ncpu`), 103079215104 bytes of memory (96 GiB, `hw.memsize`).

## Software

- macOS 27.2.1 (26B131), Darwin 27.2.0 arm64. Xcode SDK 27.2.
- CMake 4.5.1, Ninja 1.13.2.
- Apple clang 21.0.0 (clang-2100.4.1.1), CMake id `AppleClang 21.0.0.21000401`, `/usr/bin/c++`.
- GCC 14.4.0 (Homebrew), `/opt/homebrew/bin/g++-14`.
- Build type Release. The full compile commands are at the top of each `.txt`. They are taken from `compile_commands.json`, which omits only the dependency-file options (`-MD -MT -MF`).

## Commands

Run from the repository root of a checkout of the commit above.

| Compiler | Build command | Run command | Raw output | Build log |
|---|---|---|---|---|
| Apple clang 21.0.0 | `rm -rf build && cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build` | `./build/tests/m0_sphere_snell_analytic` | [appleclang-21.0.0.txt](appleclang-21.0.0.txt) | [appleclang-21.0.0.build.log](appleclang-21.0.0.build.log) |
| GCC 14.4.0 | `rm -rf build && cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++-14 && cmake --build build` | `./build/tests/m0_sphere_snell_analytic` | [gcc-14.4.0.txt](gcc-14.4.0.txt) | [gcc-14.4.0.build.log](gcc-14.4.0.build.log) |

Each run exited 0 with empty standard error, and a second run of the test printed byte-identical output. Both build logs contain no warning. `ctest --test-dir build --output-on-failure --no-tests=error` passed 1/1 after each build.

## Result

- Both compilers: every status matched, every quantity was finite, and the test exited 0.
- From the first sub-case line onward, the two outputs are byte-identical. They differ only in the compiler line and the compile commands.
- SHA-256 of `appleclang-21.0.0.txt`: `3b4e829f571aec141f438c6a0bd5865a6cc4595aabbedd36ae0651275db3ead9`.
- SHA-256 of `gcc-14.4.0.txt`: `ed46b9c1a068ef90c8ae7594945b4c667eed0eac7ee3d40bf0a941a5f6a92d6e`.

## Discarded run

A first GCC attempt passed the compiler option with a leading space, as one argument. CMake printed "Ignoring extra path from command line" and configured Apple clang, so that output named AppleClang. It was discarded as not a GCC run, and both compilers were rerun with the commands above.
