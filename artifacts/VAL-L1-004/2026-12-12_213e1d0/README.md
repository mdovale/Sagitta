# VAL-L1-004 measurement, 2026-12-12

First measurement of `l1_two_surface_fan_analytic` ([VAL-L1-004](../../../docs/VALIDATION.md#val-l1-004-meridional-fan-through-two-surfaces)). The tolerance was `unset` when this was measured, and this record does not set one. The files next to this page are unedited: each `.txt` is the test's standard output, and each `.build.log` is the build that produced that binary. The MSVC files keep the line endings that machine wrote.

## Commit

- Full hash: `213e1d0aa59a9cefa5733fe426985f6f9aef1e3eb83d6820cf67641929114291`
- The Apple machine and the NVIDIA machine both ran that commit. `build/` is ignored.
- On the Apple machine, `git status --porcelain` printed `?? .DS_Store` before the runs. That file is untracked and is not part of the commit. No tracked file changed.
- On the NVIDIA machine, `git status --porcelain` printed nothing before the build and after the runs.

## Apple machine

- Hardware: Apple M5 Ultra (`hw.model` Mac17,15), 30 logical CPUs (`hw.ncpu`), 103079215104 bytes of memory (96 GiB, `hw.memsize`).
- Software: macOS 27.2.1 (26B131), Darwin 27.2.0 arm64. CMake 4.5.1, Ninja 1.13.2. Apple clang 21.0.0 (clang-2100.4.1.1), CMake id `AppleClang 21.0.0.21000401`, `/usr/bin/c++`. GCC 14.4.0 (Homebrew), `/opt/homebrew/bin/g++-14`.
- Build type Release. The full compile commands are at the top of each `.txt`. They are taken from `compile_commands.json`, which omits only the dependency-file options (`-MD -MT -MF`).

## NVIDIA machine

- Hardware: NVIDIA GeForce RTX 4090, driver 621.24 (`nvidia-smi`). This test is the CPU reference; the GPU is not used.
- Software: Microsoft Windows 11 Pro. `ver` reports Microsoft Windows [Version 10.0.26300.10251]. CMake 4.3.1-msvc1, Ninja 1.13.2. Host compiler MSVC 19.52.37029.0 (`cl` toolset 14.52.37025). The test prints `MSVC 19.52.37029.0`.
- Build type Release. The host compile commands are at the top of `msvc-19.52.txt`. `msvc-19.52.build.log` is the output of `cmake --build build` only. Configure ran in the same `cmd` process immediately before that redirect. The build log shows no warning.

## Commands

| Compiler | Build command | Run command | Raw output | Build log |
|---|---|---|---|---|
| Apple clang 21.0.0 | `rm -rf build && cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build` | `./build/tests/l1_two_surface_fan_analytic` | [appleclang-21.0.0.txt](appleclang-21.0.0.txt) | [appleclang-21.0.0.build.log](appleclang-21.0.0.build.log) |
| GCC 14.4.0 | `rm -rf build && cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++-14 && cmake --build build` | `./build/tests/l1_two_surface_fan_analytic` | [gcc-14.4.0.txt](gcc-14.4.0.txt) | [gcc-14.4.0.build.log](gcc-14.4.0.build.log) |
| MSVC 19.52 | `call C:\src\devcmd.bat`, then `if exist build rmdir /s /q build` and `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build` | `build\tests\l1_two_surface_fan_analytic.exe` | [msvc-19.52.txt](msvc-19.52.txt) | [msvc-19.52.build.log](msvc-19.52.build.log) |

Each run exited 0 with empty standard error, and a second run of the same binary printed byte-identical output. `ctest --test-dir build --output-on-failure --no-tests=error` passed 7/7 after each build.

## Result

- Every status matched, every printed value was finite, and the test exited 0. Each line is marked `(tolerance unset)`.
- From the first sub-case line onward, the Apple clang and GCC outputs are byte-identical. They differ only in the compiler line and the compile commands.
- The largest printed length error on Apple clang and GCC is 3.552713679e-15 mm: sample C `s1 |t - t_exp|` and sample A `s1 |F(P)|`. MSVC prints the same sample C `|t - t_exp|`. Eighteen result lines differ between MSVC and Apple clang.
- SHA-256 of `appleclang-21.0.0.txt`: `304fd37194ef124966bbece9510dc8c781e86605554058dd7f55bb7da54b9e75`.
- SHA-256 of `gcc-14.4.0.txt`: `91358a29f4d88924b6c3f4537722d613884253199e4590de31da1fa5bbc42fd0`.
- SHA-256 of `msvc-19.52.txt`: `a9f7617b3fff3e6921492b14da4e19ff34d6808305ea1d9c153637736a9bcd7d`.
