# VAL-L1-002 measurement, 2026-12-12

First measurement of `l1_meridional_fan_parity_metal` and `l1_meridional_fan_parity_cuda` ([VAL-L1-002](../../../docs/VALIDATION.md#val-l1-002-fan-parity-for-val-l1-001)). The tolerance was `unset` when this was measured, and this record does not set one. The files next to this page are unedited: each `.txt` is the test's standard output, and each `.build.log` is the build that produced that binary. The CUDA files keep the line endings that machine wrote.

## Commit

- Full hash: `213e1d0aa59a9cefa5733fe426985f6f9aef1e3eb83d6820cf67641929114291`
- Both machines ran that commit. `build/` is ignored.
- On the Apple machine, `git status --porcelain` printed `?? .DS_Store` before the runs. That file is untracked and is not part of the commit. No tracked file changed.
- On the NVIDIA machine, `git status --porcelain` printed nothing before the build and after the runs.

## Apple machine

- Hardware: Apple M5 Ultra (`hw.model` Mac17,15), 30 logical CPUs (`hw.ncpu`), 103079215104 bytes of memory (96 GiB, `hw.memsize`). The test names the GPU `Apple M5 Ultra`.
- Software: macOS 27.2.1 (26B131). CMake 4.5.1, Ninja 1.13.2. Apple clang 21.0.0, CMake id `AppleClang 21.0.0.21000401`, `/usr/bin/c++`. Metal compiler `Apple metal version 32023.922 (metalfe-32023.922.4)`, SDK macosx 27.2. CUDA is off: configure found no CUDA compiler.
- Build type Release. Flags printed by the test: `-fno-fast-math -ffp-contract=on`. The `metal` and `metallib` commands are in the test output.

## NVIDIA machine

- Hardware: NVIDIA GeForce RTX 4090, compute capability 8.9, driver 621.24 (`nvidia-smi`). The test reports CUDA driver and runtime 13.5 (raw 13050).
- Software: Microsoft Windows 11 Pro. `ver` reports Microsoft Windows [Version 10.0.26300.10251]. CMake 4.3.1-msvc1, Ninja 1.13.2. Host compiler MSVC 19.52.37029.0 (`cl` toolset 14.52.37025). `nvcc` 13.5.37. Metal is off.
- Build type Release. The test prints `--ftz=false --prec-div=true --prec-sqrt=true --fmad=true`. `nvcc-13.5.37.build.log` is the output of `cmake --build build` only. Configure ran in the same `cmd` process immediately before that redirect. The build log shows no warning.

## Commands

| Machine | Build command | Run command | Raw output | Build log |
|---|---|---|---|---|
| Apple | `rm -rf build && cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build` | `./build/tests/l1_meridional_fan_parity_metal` | [metal-32023.922.txt](metal-32023.922.txt) | [metal-32023.922.build.log](metal-32023.922.build.log) |
| NVIDIA | `call C:\src\devcmd.bat`, then `if exist build rmdir /s /q build` and `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build` | `build\tests\l1_meridional_fan_parity_cuda.exe` | [nvcc-13.5.37.txt](nvcc-13.5.37.txt) | [nvcc-13.5.37.build.log](nvcc-13.5.37.build.log) |

Each run exited 0 with empty standard error, and a second run of the same binary printed byte-identical output. `ctest --test-dir build --output-on-failure --no-tests=error` passed 7/7 after each build.

## Result

- Both backends: all four statuses match the CPU fp64 fan, every printed value is finite, and the test exits 0. Each line is marked `(tolerance unset)`.
- Largest value, the same on both backends: `|F(P)|` is 1.579637608e-06 mm (sample B). `|t - t_ref|` and `max|P - P_ref|` on that sample are 8.291508919e-07 mm.
- Three result lines differ. Sample A `|t - t_ref|` and `max|P - P_ref|` are 1.776356839e-15 mm on Metal and 0 on CUDA. Sample C `|F(P)|` is 2.849324445e-07 mm on Metal and 2.849324447e-07 mm on CUDA.
- SHA-256 of `metal-32023.922.txt`: `8a2c1e327fab207c57ac70378651e53bf59837dea9be88f3b0c0f1cc5c14f637`.
- SHA-256 of `nvcc-13.5.37.txt`: `f82ca82e9515cc06bf31d60a8cdf4132b5fa49e2af222ed0047029ac5bf89ff6`.
