# VAL-L7-001 measurement, 2026-12-18

Performance report for the existing single-ray `trace_sphere` kernel on Metal and on CUDA ([VAL-L7-001](../../../docs/VALIDATION.md#val-l7-001-one-ray-trace_sphere-launch-timing)). The workload launches that kernel one ray at a time. The files next to this page are unedited command output. The Windows files keep the line endings that machine wrote.

The host interval includes the wait the existing launch already performs, and the setup that function repeats on every call. A reader who treats the tick count as device-only kernel time is reading a quantity this report does not claim.

## Commit

- Full hash: `65a840870e0047de0947f11ffac0cd6e5dd8fc9d0a39953054696c7c37b7b936`
- Both machines ran that commit. `build/` is ignored.
- On the Apple machine, `git status --porcelain` printed nothing before and after the run ([before](git-status-before-apple.txt), [after](git-status-after-apple.txt)).
- On MAGI-PC, `git status --porcelain` printed nothing before and after the run ([before](git-status-before-windows.txt), [after](git-status-after-windows.txt)).

## Apple machine

1. **Hardware.** CPU brand string from `sysctl machdep.cpu.brand_string`: Apple M5 Ultra ([cpu-brand.txt](cpu-brand.txt)). `sysctl hw.model hw.ncpu hw.memsize` printed `hw.model: Mac17,15`, `hw.ncpu: 30`, and `hw.memsize: 103079215104` ([sysctl-hw.txt](sysctl-hw.txt)). The benchmark names the GPU `Apple M5 Ultra`. Power settings in use are the unedited `pmset -g` output, which includes `lowpowermode 0` ([pmset-g.txt](pmset-g.txt)).
2. **Software.** `sw_vers` printed macOS 27.2.1, build 26B131 ([sw_vers.txt](sw_vers.txt)). Host compiler `/usr/bin/c++` is Apple clang version 21.0.0 (clang-2100.5.3.3), and the configure log identifies AppleClang 21.0.0.21000503 ([cxx-version-apple.txt](cxx-version-apple.txt), [configure-build-apple.log](configure-build-apple.log)). CMake 4.5.1 ([cmake-version-apple.txt](cmake-version-apple.txt)). Ninja 1.13.2 ([ninja-version-apple.txt](ninja-version-apple.txt)). The benchmark prints Metal `Apple metal version 32023.928 (metalfe-32023.928.1)`, SDK `macosx 27.3`, flags `-fno-fast-math -ffp-contract=on`, and build type Release. CUDA is off: configure found no CUDA compiler.
3. **Commit.** The hash above, from a clean working tree ([commit-apple.txt](commit-apple.txt), [date-apple.txt](date-apple.txt)).
4. **Command.** From that checkout: `cmake -S . -B /tmp/sagitta-l7-apple -G Ninja -DCMAKE_BUILD_TYPE=Release`, then `cmake --build /tmp/sagitta-l7-apple`. The command that produced the raw output was `/tmp/sagitta-l7-apple/tests/l7_trace_sphere_bench_metal`.
5. **Raw output.** [l7_trace_sphere_bench_metal.txt](l7_trace_sphere_bench_metal.txt). Standard error was empty ([l7_trace_sphere_bench_metal.err](l7_trace_sphere_bench_metal.err)). SHA-256: `16a794feda11b3f210b0c5e4d17765c812ca2235a9377af8a72b0b996e9c0cd1`.
6. **Warmup.** One repetition of the same seven launches. Its tick count is the warmup line in the raw output. It is excluded from the minimum, the median, and the maximum. That exclusion is enough for this report because the timed result is the three following repetitions, and their minimum, median, and maximum are the variance line. The exclusion does not record a device power state.
7. **Variance.** Three timed repetitions. No repetition was discarded. The raw output prints `variance samples 3 minimum 3117500 median 3186458 maximum 4293292 (tolerance to be set by measurement)`. The regression bound stays those words.
8. **Correctness.** `l7_trace_sphere_bench_metal` printed `result: pass, 0 failure(s)`. On the same build, `ctest --test-dir /tmp/sagitta-l7-apple --output-on-failure --no-tests=error` passed 14 tests, including `m1_sphere_snell_parity_metal` and `l7_trace_sphere_bench_metal` ([ctest-apple.txt](ctest-apple.txt)).

## MAGI-PC

1. **Hardware.** `Get-CimInstance Win32_Processor` printed `Intel(R) Core(TM) i7-9700K CPU @ 3.60GHz` ([cpu-windows.txt](cpu-windows.txt)). `Get-CimInstance Win32_ComputerSystem` printed `TotalPhysicalMemory : 68647079936` ([memory-windows.txt](memory-windows.txt)). The benchmark names the GPU `NVIDIA GeForce RTX 4090`, compute capability 8.9. `nvidia-smi` is stored unedited ([nvidia-smi.txt](nvidia-smi.txt)); its table names that GPU and driver 621.24. The active power scheme from `powercfg /getactivescheme` is `Power Scheme GUID: 8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c  (High performance)` ([powercfg-getactivescheme.txt](powercfg-getactivescheme.txt)). The nvidia-smi table also has a Perf column; this page does not interpret it.
2. **Software.** `ver` printed `Microsoft Windows [Version 10.0.26300.10251]` ([ver.txt](ver.txt)). `Get-CimInstance Win32_OperatingSystem` printed caption `Microsoft Windows 11 Pro` and version `10.0.26300` ([os-windows.txt](os-windows.txt)). The same `cmd` process started with `call C:\src\devcmd.bat`. CMake 4.3.1-msvc1 ([cmake-version-windows.txt](cmake-version-windows.txt)). Ninja 1.13.2 ([ninja-version-windows.txt](ninja-version-windows.txt)). `cl` printed `Microsoft (R) C/C++ Optimizing Compiler Version 19.52.37029 for x64` ([cl-version.txt](cl-version.txt)). `nvcc` printed release 13.5, V13.5.37 ([nvcc-version.txt](nvcc-version.txt)). The benchmark prints CUDA driver and runtime 13.5 (raw 13050), compiler `NVIDIA nvcc 13.5.37`, flags `--ftz=false --prec-div=true --prec-sqrt=true --fmad=true`, and build type Release. Metal is off.
3. **Commit.** The same full hash, from a clean working tree ([commit-windows.txt](commit-windows.txt), [date-windows.txt](date-windows.txt)).
4. **Command.** After `call C:\src\devcmd.bat` in that `cmd` process: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release`, then `cmake --build build`. The command that produced the raw output was `build\tests\l7_trace_sphere_bench_cuda.exe`.
5. **Raw output.** [l7_trace_sphere_bench_cuda.txt](l7_trace_sphere_bench_cuda.txt). Standard error was empty ([l7_trace_sphere_bench_cuda.err](l7_trace_sphere_bench_cuda.err)). SHA-256: `86070025003cab7aca9564584543023621ffe6809fbca1c7e8f462bd0a970291`.
6. **Warmup.** One repetition of the same seven launches, excluded from the minimum, the median, and the maximum, for the reason given above.
7. **Variance.** Three timed repetitions. No repetition was discarded. The raw output prints `variance samples 3 minimum 2114200 median 2186600 maximum 2589500 (tolerance to be set by measurement)`. The regression bound stays those words.
8. **Correctness.** `l7_trace_sphere_bench_cuda` printed `result: pass, 0 failure(s)`. On the same build, `ctest -N` lists `l7_trace_sphere_bench_cuda`, `m1_sphere_snell_parity_cuda`, `l1_meridional_fan_parity_cuda`, and `l1_two_surface_fan_parity_cuda` ([ctest-n-windows.txt](ctest-n-windows.txt)). `ctest --test-dir build --output-on-failure --no-tests=error` passed 14 tests, including those four ([ctest-windows.txt](ctest-windows.txt)). The configure and build log is [configure-build-windows.log](configure-build-windows.log).

## Comparison

The Apple machine and MAGI-PC differ in hardware and in software. The hardware difference includes the CPU, the GPU, and the memory size recorded above. The software difference includes the operating system, the compiler, the GPU stack, and the build recorded above. The effect cannot be attributed to the backend alone. This report does not rank the backends.
