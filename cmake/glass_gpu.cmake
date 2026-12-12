# Metal and CUDA are optional. A missing toolchain does not fail the configure.
# The CPU library and m0_sphere_snell_analytic stay available either way.
# ADR-0002 is the decision.

option(GLASS_ENABLE_METAL "Build the Metal backend when the Metal compiler is available" ON)
option(GLASS_ENABLE_CUDA "Build the CUDA backend when a CUDA compiler is available" ON)

set(GLASS_METAL_FP_FLAGS "-fno-fast-math -ffp-contract=on")

if(GLASS_ENABLE_METAL AND APPLE)
  execute_process(
    COMMAND xcrun -sdk macosx --find metal
    RESULT_VARIABLE GLASS_METAL_FIND_RC
    OUTPUT_QUIET ERROR_QUIET)
  find_library(GLASS_METAL_FRAMEWORK Metal)
  find_library(GLASS_FOUNDATION_FRAMEWORK Foundation)
  if(NOT GLASS_METAL_FIND_RC EQUAL 0)
    message(STATUS "Glass Metal backend: OFF (xcrun metal not found)")
  elseif(NOT GLASS_METAL_FRAMEWORK OR NOT GLASS_FOUNDATION_FRAMEWORK)
    message(STATUS "Glass Metal backend: OFF (Metal or Foundation framework not found)")
  else()
    execute_process(
      COMMAND xcrun -sdk macosx metal --version
      OUTPUT_VARIABLE GLASS_METAL_VERSION
      OUTPUT_STRIP_TRAILING_WHITESPACE)
    string(REGEX REPLACE "\n.*" "" GLASS_METAL_VERSION "${GLASS_METAL_VERSION}")
    execute_process(
      COMMAND xcrun -sdk macosx --show-sdk-version
      OUTPUT_VARIABLE GLASS_METAL_SDK_VERSION
      OUTPUT_STRIP_TRAILING_WHITESPACE)
    set(GLASS_METAL_SDK "macosx ${GLASS_METAL_SDK_VERSION}")

    set(CMAKE_OBJCXX_STANDARD 20)
    set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
    set(CMAKE_OBJCXX_EXTENSIONS OFF)
    enable_language(OBJCXX)

    set(GLASS_METAL_SRC "${PROJECT_SOURCE_DIR}/src/metal/trace_sphere.metal")
    set(GLASS_METAL_AIR "${CMAKE_CURRENT_BINARY_DIR}/trace_sphere.air")
    set(GLASS_METAL_LIB "${CMAKE_CURRENT_BINARY_DIR}/trace_sphere.metallib")
    set(GLASS_GPU_INCLUDE "${PROJECT_SOURCE_DIR}/src/gpu")
    set(GLASS_METAL_COMPILE_COMMAND
        "xcrun -sdk macosx metal -c ${GLASS_METAL_FP_FLAGS} -I ${GLASS_GPU_INCLUDE} ${GLASS_METAL_SRC} -o ${GLASS_METAL_AIR}")
    set(GLASS_METAL_LINK_COMMAND
        "xcrun -sdk macosx metallib ${GLASS_METAL_AIR} -o ${GLASS_METAL_LIB}")

    add_custom_command(
      OUTPUT "${GLASS_METAL_LIB}"
      COMMAND xcrun -sdk macosx metal -c -fno-fast-math -ffp-contract=on -I
              "${GLASS_GPU_INCLUDE}" "${GLASS_METAL_SRC}" -o "${GLASS_METAL_AIR}"
      COMMAND xcrun -sdk macosx metallib "${GLASS_METAL_AIR}" -o "${GLASS_METAL_LIB}"
      DEPENDS "${GLASS_METAL_SRC}" "${GLASS_GPU_INCLUDE}/trace_sphere_gpu.hpp"
      COMMENT "Compiling trace_sphere.metal"
      VERBATIM)
    add_custom_target(glass_trace_sphere_metallib DEPENDS "${GLASS_METAL_LIB}")

    add_library(glass_metal STATIC src/metal/trace_sphere.mm)
    add_library(glass::metal ALIAS glass_metal)
    add_dependencies(glass_metal glass_trace_sphere_metallib)
    target_include_directories(glass_metal PUBLIC include PRIVATE src/gpu)
    target_link_libraries(glass_metal PUBLIC glass::core)
    target_link_libraries(glass_metal PRIVATE "${GLASS_METAL_FRAMEWORK}" "${GLASS_FOUNDATION_FRAMEWORK}")
    target_compile_features(glass_metal PUBLIC cxx_std_20)
    set_target_properties(glass_metal PROPERTIES OBJCXX_STANDARD 20 OBJCXX_STANDARD_REQUIRED YES
                                                 OBJCXX_EXTENSIONS OFF)
    target_compile_definitions(glass_metal PRIVATE "GLASS_TRACE_SPHERE_METALLIB=\"${GLASS_METAL_LIB}\"")
    message(STATUS "Glass Metal backend: ON (${GLASS_METAL_VERSION})")
  endif()
else()
  message(STATUS "Glass Metal backend: OFF")
endif()

set(GLASS_CUDA_FP_FLAGS "--ftz=false --prec-div=true --prec-sqrt=true --fmad=true")

if(GLASS_ENABLE_CUDA)
  include(CheckLanguage)
  check_language(CUDA)
  if(NOT CMAKE_CUDA_COMPILER)
    message(STATUS "Glass CUDA backend: OFF (no CUDA compiler)")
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
    add_library(glass_cuda STATIC src/cuda/trace_sphere.cu)
    add_library(glass::cuda ALIAS glass_cuda)
    target_include_directories(glass_cuda PUBLIC include PRIVATE src/gpu)
    target_link_libraries(glass_cuda PUBLIC glass::core)
    target_compile_features(glass_cuda PUBLIC cxx_std_20)
    set_target_properties(glass_cuda PROPERTIES CUDA_STANDARD 20 CUDA_STANDARD_REQUIRED YES
                                                CUDA_EXTENSIONS OFF)
    target_compile_options(
      glass_cuda PRIVATE
      "$<$<COMPILE_LANGUAGE:CUDA>:--ftz=false;--prec-div=true;--prec-sqrt=true;--fmad=true>")
    set(GLASS_CUDA_COMPILER_LABEL "NVIDIA nvcc ${CMAKE_CUDA_COMPILER_VERSION}")
    set(GLASS_CUDA_COMPILER_PATH "${CMAKE_CUDA_COMPILER}")
    message(STATUS "Glass CUDA backend: ON (${GLASS_CUDA_COMPILER_LABEL})")
  endif()
else()
  message(STATUS "Glass CUDA backend: OFF")
endif()
