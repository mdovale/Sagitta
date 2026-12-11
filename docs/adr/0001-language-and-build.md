# ADR-0001: Language and build for the CPU fp64 core

- Status: Accepted (test: `m0_sphere_snell_analytic`). The maintainer accepted it on 2026-12-11, after the test built and ran with C++20 and CMake under Apple clang 21.0.0 and GCC 14.4.0 (measurement artifact [`artifacts/VAL-M0-001/2026-12-11_523b8c2`](../../artifacts/VAL-M0-001/2026-12-11_523b8c2/README.md)).
- Date: 2026-12-11
- Roadmap item: [M0](../ROADMAP.md#m0)

## Context

M0 cannot be scaffolded without choosing a language and a build system. The M0 code is a host-side CPU fp64 trace of one ray, with one test. Later milestones add hand-written Metal and CUDA backends behind one abstraction (invariant 7 in [ARCHITECTURE.md](../ARCHITECTURE.md#invariants)). Later GPU backends and possible language bindings are an evaluation criterion here, not part of the decision. The maintainer develops on macOS (Apple Silicon), Windows 11, and Ubuntu.

## Decision

1. The core is written in C++20, with compiler extensions off.
2. The build system is CMake, with tests registered through CTest.
3. The core computes in fp64 on the CPU and is the reference for every later GPU result.
4. Minimum CMake version: 3.20.4. The policy range is capped at the newest CMake release at the time of writing, 4.5: `cmake_minimum_required(VERSION 3.20.4...4.5)`. When the scaffold first builds, the cap is reset to the newest version actually built with. The scaffold first built with CMake 4.5.1, so the cap stays 4.5.

Not decided here: any GPU API, any binding language, any third-party library (including a test framework), data layout, or the generator. Each needs the maintainer, and an ADR when the next piece of work cannot proceed without it.

## Evaluation criteria

- **Fits M0 with no dependency.** The C++20 language and standard library cover scalar fp64 arithmetic, `std::sqrt`, and a test executable. CTest runs a test executable and treats exit code 0 as a pass, so no third-party test framework is needed.
- **Builds on all three development operating systems.** On Windows, CMake 3.20.4 is the first release that maps C++20 to MSVC's final `/std:c++20` switch (written `-std:c++20` in CMake's sources) for MSVC 19.29.30129 or newer. Release 3.20.3 still mapped it to `-std:c++latest`. That sets the minimum version. Compilers on macOS and Ubuntu are not a constraint at this floor.
- **Later GPU backends and bindings.** This criterion rests on an unverified assumption, to be checked against cited sources when M1 starts: both planned GPU kernel languages are C++ dialects. If that holds:
  - A C++ host could share scalar math and plain data definitions with kernels without a foreign-function boundary.
  - Rust would add such a boundary for both backends.
  - Swift would add one for the CUDA backend, which runs on Windows or Ubuntu.
  - For later bindings, either alternative would put a second boundary between the binding and the kernels.
  - Under this assumption, Rust and Swift make the later path harder, and C++ does not.
- **Reviewability.** GPU, graphics and optics engineers can read C++ and CMake without learning a new toolchain.

## Consequences

- C++ allows undefined behavior and unsafe memory use. Mitigations such as sanitizers or warnings-as-errors are build options to evaluate, not decisions recorded here.
- Results can differ between compilers through floating-point contraction. This is tracked as an axis in [NUMERICS.md](../NUMERICS.md#precision-policy), not decided here.
- Revisit this ADR at M1 if the kernel-language assumption is false, or if a required platform lacks a C++20 compiler.
- **Acceptance:** this ADR becomes Accepted, naming the test `m0_sphere_snell_analytic`, when that test builds and runs with the decided language and build.

## Evidence

All accessed 2026-12-11. Provenance-log entry: PROV-0003 in [CLEAN_ROOM.md](../CLEAN_ROOM.md#provenance-log).

- `cxx_std_20` was added in CMake 3.12: https://cmake.org/cmake/help/v4.5/prop_gbl/CMAKE_CXX_KNOWN_FEATURES.html
- `cmake_minimum_required` version-range syntax exists since 3.12. CMake 4.0 rejects policy versions below 3.5, and CMake 3.31 and newer warn on policy versions below 3.10: https://cmake.org/cmake/help/v4.5/command/cmake_minimum_required.html
- MSVC C++20 flag mapping:
  - In tag v3.20.4, C++20 maps to `-std:c++20` for MSVC 19.29.30129 and newer: https://raw.githubusercontent.com/Kitware/CMake/v3.20.4/Modules/Compiler/MSVC-CXX.cmake
  - In tag v3.20.3, it maps to `-std:c++latest`: https://raw.githubusercontent.com/Kitware/CMake/v3.20.3/Modules/Compiler/MSVC-CXX.cmake
  - Release announcement: https://discourse.cmake.org/t/cmake-3-20-4-available-for-download/3570
- MSVC added `/std:c++20` in Visual Studio 2019 16.11: https://devblogs.microsoft.com/cppblog/msvc-cpp20-and-the-std-cpp20-switch/
- `ctest --test-dir` exists since CMake 3.20, and `add_test` treats exit code 0 as a pass:
  - https://cmake.org/cmake/help/v4.5/manual/ctest.1.html
  - https://cmake.org/cmake/help/v4.5/command/add_test.html
- The latest CMake release at the time of writing is 4.5.1, tagged 2026-11-19: https://github.com/Kitware/CMake/releases/tag/v4.5.1
