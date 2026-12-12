# VAL-M1-001 measurement, 2026-12-12

First measurement of `m1_sphere_snell_parity_metal` and `m1_sphere_snell_parity_cuda` ([VAL-M1-001](../../../docs/VALIDATION.md#val-m1-001-cross-backend-parity-for-val-m0-001)). The tolerance was `unset` when this was measured, and this record does not set one. The files next to this page are unedited: each `.txt` is the test's standard output, and each `.build.log` is the combined output of configure and build. The CUDA files keep the line endings that machine wrote.

## Commit

- Full hash: `47a4f99fa9123dc8ed7359c538e2d7c8f1e0ed1f5ff3f235c606bcbb08c49d34`
- Both machines ran that commit. `build/` is ignored.
- On the Apple machine, `git status --porcelain` printed `?? .DS_Store` before and after the run. That file is untracked and is not part of the commit. No tracked file changed.
- On the NVIDIA machine, `git status --porcelain` printed nothing before and after the run.

## Apple machine

- Hardware: Apple M5 Ultra (`hw.model` Mac17,15), 30 logical CPUs (`hw.ncpu`), 103079215104 bytes of memory (96 GiB, `hw.memsize`). The test names the GPU `Apple M5 Ultra`.
- Software: macOS 27.2.1 (26B131). CMake 4.5.1, Ninja 1.13.2. Apple clang 21.0.0, CMake id `AppleClang 21.0.0.21000401`, `/usr/bin/c++`. Metal compiler `Apple metal version 32023.922 (metalfe-32023.922.4)`, SDK macosx 27.2. CUDA is off: configure found no CUDA compiler.
- Build type Release. Flags printed by the test: `-fno-fast-math -ffp-contract=on`. The `metal` and `metallib` commands are in the test output.

## NVIDIA machine

- Hardware: NVIDIA GeForce RTX 4090, compute capability 8.9, driver 621.24 (`nvidia-smi`). The test reports CUDA driver and runtime 13.5 (raw 13050).
- Software: Microsoft Windows 11 Pro. `ver` reports Microsoft Windows [Version 10.0.26300.10251]. CMake 4.3.1-msvc1, Ninja 1.13.2. Host compiler MSVC 19.52.37029.0 (`cl` 19.52.37025 toolset). `nvcc` 13.5.37. Metal is off.
- Build type Release. The test prints `--ftz=false --prec-div=true --prec-sqrt=true --fmad=true`. `compile_commands.json` records the kernel command as:

```
C:\PROGRA~1\NVIDIA~2\CUDA\v13.5\bin\nvcc.exe -forward-unknown-to-host-compiler -D_MBCS -IC:\Users\Ai\Work\Glass\include -IC:\Users\Ai\Work\Glass\src\gpu -D_WINDOWS -Xcompiler=" /EHsc" -Xcompiler="-O2 -Ob2" -DNDEBUG -std=c++20 -arch=native -Xcompiler=-MD --ftz=false --prec-div=true --prec-sqrt=true --fmad=true -x cu -c C:\Users\Ai\Work\Glass\src\cuda\trace_sphere.cu -o CMakeFiles\glass_cuda.dir\src\cuda\trace_sphere.cu.obj -Xcompiler=-FdCMakeFiles\glass_cuda.dir\glass_cuda.pdb,-FS
```

The host objects were compiled with `/W4`. The build log shows no warning.

## Commands

| Machine | Build command | Run command | Raw output | Build log |
|---|---|---|---|---|
| Apple | `rm -rf build && cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build` | `./build/tests/m1_sphere_snell_parity_metal` | [metal-32023.922.txt](metal-32023.922.txt) | [metal-32023.922.build.log](metal-32023.922.build.log) |
| NVIDIA | `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build`, after `call C:\src\devcmd.bat` in the same `cmd` process | `build\tests\m1_sphere_snell_parity_cuda.exe` | [nvcc-13.5.37.txt](nvcc-13.5.37.txt) | [nvcc-13.5.37.build.log](nvcc-13.5.37.build.log) |

Each run exited 0 with empty standard error, and a second run of the same binary printed byte-identical output. `ctest --test-dir build --output-on-failure --no-tests=error` passed 2/2 after each build (`m0_sphere_snell_analytic` and the parity test for that machine).

## Result

- Both backends: all seven statuses match the CPU fp64 reference, every printed value is finite, and the test exits 0. Each line is marked `(tolerance unset)`.
- Largest values, the greater of the two backends: `|t - t_ref|` and `max|P - P_ref|` are 3.814697269e-06 mm (sub-case E). `|F(P)|` is 3.683567407e-06 mm (sub-case E). `|P - (P0 + t d)|` is 3.076622924e-07 mm (sub-case C). `max|n_hat - n_hat_ref|` is 8.344650282e-08 (sub-case E). `max|d' - d'_ref|` is 7.009371994e-08 and `abs(|d'| - 1)` is 6.956822030e-08 (sub-case A). The Snell residual is 2.980232239e-08 (sub-case D). `|P_x|` and `|d'_x|` are 0.
- Three printed residuals differ between the backends in the last digit of the `%.9e` field: sub-case C `|F(P)|`, sub-case D `max|P - P_ref|`, and sub-case E `|F(P)|`.
- SHA-256 of `metal-32023.922.txt`: `ad27a709b93d1951696273b3f0ed15715978c4db1a9227fee6d2392e910d6e9b`.
- SHA-256 of `nvcc-13.5.37.txt`: `2dd6cc4a3fa3c5e782b9d9bd152d0fe91c8cdde0f27df1471ffd3a60f3a202cf`.
