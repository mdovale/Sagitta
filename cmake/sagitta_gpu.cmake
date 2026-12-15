# Metal and CUDA are optional. A missing toolchain does not fail the configure.
# The CPU library and m0_sphere_snell_analytic stay available either way.
# ADR-0002 is the decision.

option(SAGITTA_ENABLE_METAL "Build the Metal backend when the Metal compiler is available" ON)
option(SAGITTA_ENABLE_CUDA "Build the CUDA backend when a CUDA compiler is available" ON)

set(SAGITTA_METAL_FP_FLAGS "-fno-fast-math -ffp-contract=on")

if(SAGITTA_ENABLE_METAL AND APPLE)
  execute_process(
    COMMAND xcrun -sdk macosx --find metal
    RESULT_VARIABLE SAGITTA_METAL_FIND_RC
    OUTPUT_QUIET ERROR_QUIET)
  find_library(SAGITTA_METAL_FRAMEWORK Metal)
  find_library(SAGITTA_FOUNDATION_FRAMEWORK Foundation)
  if(NOT SAGITTA_METAL_FIND_RC EQUAL 0)
    message(STATUS "Sagitta Metal backend: OFF (xcrun metal not found)")
  elseif(NOT SAGITTA_METAL_FRAMEWORK OR NOT SAGITTA_FOUNDATION_FRAMEWORK)
    message(STATUS "Sagitta Metal backend: OFF (Metal or Foundation framework not found)")
  else()
    execute_process(
      COMMAND xcrun -sdk macosx metal --version
      OUTPUT_VARIABLE SAGITTA_METAL_VERSION
      OUTPUT_STRIP_TRAILING_WHITESPACE)
    string(REGEX REPLACE "\n.*" "" SAGITTA_METAL_VERSION "${SAGITTA_METAL_VERSION}")
    execute_process(
      COMMAND xcrun -sdk macosx --show-sdk-version
      OUTPUT_VARIABLE SAGITTA_METAL_SDK_VERSION
      OUTPUT_STRIP_TRAILING_WHITESPACE)
    set(SAGITTA_METAL_SDK "macosx ${SAGITTA_METAL_SDK_VERSION}")

    set(CMAKE_OBJCXX_STANDARD 20)
    set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
    set(CMAKE_OBJCXX_EXTENSIONS OFF)
    enable_language(OBJCXX)

    set(SAGITTA_METAL_SRC "${PROJECT_SOURCE_DIR}/src/metal/trace_sphere.metal")
    set(SAGITTA_METAL_AIR "${CMAKE_CURRENT_BINARY_DIR}/trace_sphere.air")
    set(SAGITTA_METAL_LIB "${CMAKE_CURRENT_BINARY_DIR}/trace_sphere.metallib")
    set(SAGITTA_GPU_INCLUDE "${PROJECT_SOURCE_DIR}/src/gpu")
    set(SAGITTA_METAL_COMPILE_COMMAND
        "xcrun -sdk macosx metal -c ${SAGITTA_METAL_FP_FLAGS} -I ${SAGITTA_GPU_INCLUDE} ${SAGITTA_METAL_SRC} -o ${SAGITTA_METAL_AIR}")
    set(SAGITTA_METAL_LINK_COMMAND
        "xcrun -sdk macosx metallib ${SAGITTA_METAL_AIR} -o ${SAGITTA_METAL_LIB}")

    add_custom_command(
      OUTPUT "${SAGITTA_METAL_LIB}"
      COMMAND xcrun -sdk macosx metal -c -fno-fast-math -ffp-contract=on -I
              "${SAGITTA_GPU_INCLUDE}" "${SAGITTA_METAL_SRC}" -o "${SAGITTA_METAL_AIR}"
      COMMAND xcrun -sdk macosx metallib "${SAGITTA_METAL_AIR}" -o "${SAGITTA_METAL_LIB}"
      DEPENDS "${SAGITTA_METAL_SRC}" "${SAGITTA_GPU_INCLUDE}/trace_sphere_gpu.hpp"
      COMMENT "Compiling trace_sphere.metal"
      VERBATIM)
    add_custom_target(sagitta_trace_sphere_metallib DEPENDS "${SAGITTA_METAL_LIB}")

    add_library(sagitta_metal STATIC src/metal/trace_sphere.mm)
    add_library(sagitta::metal ALIAS sagitta_metal)
    add_dependencies(sagitta_metal sagitta_trace_sphere_metallib)
    target_include_directories(sagitta_metal PUBLIC include PRIVATE src/gpu)
    target_link_libraries(sagitta_metal PUBLIC sagitta::core)
    target_link_libraries(sagitta_metal PRIVATE "${SAGITTA_METAL_FRAMEWORK}" "${SAGITTA_FOUNDATION_FRAMEWORK}")
    target_compile_features(sagitta_metal PUBLIC cxx_std_20)
    set_target_properties(sagitta_metal PROPERTIES OBJCXX_STANDARD 20 OBJCXX_STANDARD_REQUIRED YES
                                                 OBJCXX_EXTENSIONS OFF)
    target_compile_definitions(sagitta_metal PRIVATE "SAGITTA_TRACE_SPHERE_METALLIB=\"${SAGITTA_METAL_LIB}\"")
    message(STATUS "Sagitta Metal backend: ON (${SAGITTA_METAL_VERSION})")
  endif()
else()
  message(STATUS "Sagitta Metal backend: OFF")
endif()

set(SAGITTA_CUDA_FP_FLAGS "--ftz=false --prec-div=true --prec-sqrt=true --fmad=true")

if(SAGITTA_ENABLE_CUDA)
  include(CheckLanguage)
  check_language(CUDA)
  if(NOT CMAKE_CUDA_COMPILER)
    message(STATUS "Sagitta CUDA backend: OFF (no CUDA compiler)")
  elseif(CMAKE_VERSION VERSION_LESS 3.24)
    message(FATAL_ERROR
            "The CUDA backend needs CMake 3.24 or newer for CUDA architectures native. "
            "The CPU build stays at 3.20.4.")
  else()
    if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES OR CMAKE_CUDA_ARCHITECTURES STREQUAL "")
      set(CMAKE_CUDA_ARCHITECTURES native)
    endif()
    enable_language(CUDA)
    set(CMAKE_CUDA_STANDARD 20)
    set(CMAKE_CUDA_STANDARD_REQUIRED ON)
    set(CMAKE_CUDA_EXTENSIONS OFF)
    add_library(sagitta_cuda STATIC src/cuda/trace_sphere.cu)
    add_library(sagitta::cuda ALIAS sagitta_cuda)
    target_include_directories(sagitta_cuda PUBLIC include PRIVATE src/gpu)
    target_link_libraries(sagitta_cuda PUBLIC sagitta::core)
    target_compile_features(sagitta_cuda PUBLIC cxx_std_20)
    set_target_properties(sagitta_cuda PROPERTIES CUDA_STANDARD 20 CUDA_STANDARD_REQUIRED YES
                                                CUDA_EXTENSIONS OFF)
    target_compile_options(
      sagitta_cuda PRIVATE
      "$<$<COMPILE_LANGUAGE:CUDA>:--ftz=false;--prec-div=true;--prec-sqrt=true;--fmad=true>")
    set(SAGITTA_CUDA_COMPILER_LABEL "NVIDIA nvcc ${CMAKE_CUDA_COMPILER_VERSION}")
    set(SAGITTA_CUDA_COMPILER_PATH "${CMAKE_CUDA_COMPILER}")
    message(STATUS "Sagitta CUDA backend: ON (${SAGITTA_CUDA_COMPILER_LABEL})")
  endif()
else()
  message(STATUS "Sagitta CUDA backend: OFF")
endif()
