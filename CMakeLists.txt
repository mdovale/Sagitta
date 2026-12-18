cmake_minimum_required(VERSION 3.20.4...4.5)

project(Sagitta LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
# CMP0155 is NEW under the 4.5 policy cap and would add a module-scanning
# language mode on compilers that have a scanner. No target imports modules; a
# target that does can set CXX_SCAN_FOR_MODULES on itself.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
# The M0 test prints the exact compile commands from compile_commands.json.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# CXX and OBJCXX only. nvcc and metal receive their own flags.
if(MSVC)
  add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/W4>")
else()
  add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>"
                      "$<$<COMPILE_LANGUAGE:OBJCXX>:-Wall;-Wextra;-Wpedantic>")
endif()

add_library(sagitta_core STATIC src/intersect.cpp src/refract.cpp src/fan.cpp
                               src/transfer.cpp src/dispersion.cpp
                               src/intersect_adjoint.cpp src/image_quality.cpp
                               src/optimize.cpp)
add_library(sagitta::core ALIAS sagitta_core)
target_include_directories(sagitta_core PUBLIC include)
target_compile_features(sagitta_core PUBLIC cxx_std_20)

include(cmake/sagitta_gpu.cmake)

enable_testing()
add_subdirectory(tests)
