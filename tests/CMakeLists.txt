# CTest passes a test whose command exits 0 and fails any other exit code.

# The header records the compile command of every sagitta_core source and of
# the test itself, so the output names the flags that produced it.
set(build_info_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(build_info "${build_info_dir}/sagitta_build_info.hpp")
set(compile_commands "${PROJECT_BINARY_DIR}/compile_commands.json")
set(build_info_script "${PROJECT_SOURCE_DIR}/cmake/write_build_info.cmake")

get_target_property(recorded_sources sagitta_core SOURCES)
list(TRANSFORM recorded_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND recorded_sources
     "${CMAKE_CURRENT_SOURCE_DIR}/m0_sphere_snell_analytic.cpp")
list(JOIN recorded_sources "|" recorded_sources_arg)

set(build_info_depends "${build_info_script}")
if(CMAKE_GENERATOR MATCHES "Makefiles|Ninja")
  list(APPEND build_info_depends "${compile_commands}")
endif()

add_custom_command(
  OUTPUT "${build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${build_info}" "-DSOURCES=${recorded_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for m0_sphere_snell_analytic"
  VERBATIM)

add_executable(m0_sphere_snell_analytic m0_sphere_snell_analytic.cpp
                                        "${build_info}")
target_include_directories(m0_sphere_snell_analytic PRIVATE "${build_info_dir}")
target_link_libraries(m0_sphere_snell_analytic PRIVATE sagitta::core)
add_test(NAME m0_sphere_snell_analytic COMMAND m0_sphere_snell_analytic)

set(l1_build_info "${build_info_dir}/sagitta_l1_build_info.hpp")
get_target_property(l1_sources sagitta_core SOURCES)
list(TRANSFORM l1_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND l1_sources
     "${CMAKE_CURRENT_SOURCE_DIR}/l1_meridional_fan_analytic.cpp")
list(JOIN l1_sources "|" l1_sources_arg)

add_custom_command(
  OUTPUT "${l1_build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${l1_build_info}" "-DSOURCES=${l1_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for l1_meridional_fan_analytic"
  VERBATIM)

add_executable(l1_meridional_fan_analytic l1_meridional_fan_analytic.cpp
                                          "${l1_build_info}")
target_include_directories(l1_meridional_fan_analytic
                           PRIVATE "${build_info_dir}")
target_link_libraries(l1_meridional_fan_analytic PRIVATE sagitta::core)
add_test(NAME l1_meridional_fan_analytic COMMAND l1_meridional_fan_analytic)

set(transfer_build_info "${build_info_dir}/sagitta_l1_two_surface_build_info.hpp")
get_target_property(transfer_sources sagitta_core SOURCES)
list(TRANSFORM transfer_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND transfer_sources
     "${CMAKE_CURRENT_SOURCE_DIR}/l1_two_surface_ray_analytic.cpp")
list(JOIN transfer_sources "|" transfer_sources_arg)

add_custom_command(
  OUTPUT "${transfer_build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${transfer_build_info}" "-DSOURCES=${transfer_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for l1_two_surface_ray_analytic"
  VERBATIM)

add_executable(l1_two_surface_ray_analytic l1_two_surface_ray_analytic.cpp
                                           "${transfer_build_info}")
target_include_directories(l1_two_surface_ray_analytic
                           PRIVATE "${build_info_dir}")
target_link_libraries(l1_two_surface_ray_analytic PRIVATE sagitta::core)
add_test(NAME l1_two_surface_ray_analytic COMMAND l1_two_surface_ray_analytic)

set(fan2_build_info "${build_info_dir}/sagitta_l1_two_surface_fan_build_info.hpp")
get_target_property(fan2_sources sagitta_core SOURCES)
list(TRANSFORM fan2_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND fan2_sources
     "${CMAKE_CURRENT_SOURCE_DIR}/l1_two_surface_fan_analytic.cpp")
list(JOIN fan2_sources "|" fan2_sources_arg)

add_custom_command(
  OUTPUT "${fan2_build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${fan2_build_info}" "-DSOURCES=${fan2_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for l1_two_surface_fan_analytic"
  VERBATIM)

add_executable(l1_two_surface_fan_analytic l1_two_surface_fan_analytic.cpp
                                           "${fan2_build_info}")
target_include_directories(l1_two_surface_fan_analytic
                           PRIVATE "${build_info_dir}")
target_link_libraries(l1_two_surface_fan_analytic PRIVATE sagitta::core)
add_test(NAME l1_two_surface_fan_analytic COMMAND l1_two_surface_fan_analytic)

set(l2_build_info "${build_info_dir}/sagitta_l2_fused_silica_build_info.hpp")
get_target_property(l2_sources sagitta_core SOURCES)
list(TRANSFORM l2_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND l2_sources
     "${CMAKE_CURRENT_SOURCE_DIR}/l2_fused_silica_sellmeier_analytic.cpp")
list(JOIN l2_sources "|" l2_sources_arg)

add_custom_command(
  OUTPUT "${l2_build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${l2_build_info}" "-DSOURCES=${l2_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for l2_fused_silica_sellmeier_analytic"
  VERBATIM)

add_executable(l2_fused_silica_sellmeier_analytic
               l2_fused_silica_sellmeier_analytic.cpp "${l2_build_info}")
target_include_directories(l2_fused_silica_sellmeier_analytic
                           PRIVATE "${build_info_dir}")
target_link_libraries(l2_fused_silica_sellmeier_analytic PRIVATE sagitta::core)
add_test(NAME l2_fused_silica_sellmeier_analytic
         COMMAND l2_fused_silica_sellmeier_analytic)

set(l3_build_info "${build_info_dir}/sagitta_l3_sphere_dt_dc_build_info.hpp")
get_target_property(l3_sources sagitta_core SOURCES)
list(TRANSFORM l3_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND l3_sources
     "${CMAKE_CURRENT_SOURCE_DIR}/l3_sphere_dt_dc_experiment.cpp")
list(JOIN l3_sources "|" l3_sources_arg)

add_custom_command(
  OUTPUT "${l3_build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${l3_build_info}" "-DSOURCES=${l3_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for l3_sphere_dt_dc_experiment"
  VERBATIM)

add_executable(l3_sphere_dt_dc_experiment l3_sphere_dt_dc_experiment.cpp
                                          "${l3_build_info}")
target_include_directories(l3_sphere_dt_dc_experiment
                           PRIVATE "${build_info_dir}")
target_link_libraries(l3_sphere_dt_dc_experiment PRIVATE sagitta::core)
add_test(NAME l3_sphere_dt_dc_experiment COMMAND l3_sphere_dt_dc_experiment)

set(l3_analytic_build_info
    "${build_info_dir}/sagitta_l3_sphere_dt_dc_analytic_build_info.hpp")
get_target_property(l3_analytic_sources sagitta_core SOURCES)
list(TRANSFORM l3_analytic_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND l3_analytic_sources
     "${CMAKE_CURRENT_SOURCE_DIR}/l3_sphere_dt_dc_analytic.cpp")
list(JOIN l3_analytic_sources "|" l3_analytic_sources_arg)

add_custom_command(
  OUTPUT "${l3_analytic_build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${l3_analytic_build_info}" "-DSOURCES=${l3_analytic_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for l3_sphere_dt_dc_analytic"
  VERBATIM)

add_executable(l3_sphere_dt_dc_analytic l3_sphere_dt_dc_analytic.cpp
                                        "${l3_analytic_build_info}")
target_include_directories(l3_sphere_dt_dc_analytic PRIVATE "${build_info_dir}")
target_link_libraries(l3_sphere_dt_dc_analytic PRIVATE sagitta::core)
add_test(NAME l3_sphere_dt_dc_analytic COMMAND l3_sphere_dt_dc_analytic)

set(l4_build_info "${build_info_dir}/sagitta_l4_image_quality_analytic_build_info.hpp")
get_target_property(l4_sources sagitta_core SOURCES)
list(TRANSFORM l4_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND l4_sources
     "${CMAKE_CURRENT_SOURCE_DIR}/l4_image_quality_analytic.cpp")
list(JOIN l4_sources "|" l4_sources_arg)

add_custom_command(
  OUTPUT "${l4_build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${l4_build_info}" "-DSOURCES=${l4_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for l4_image_quality_analytic"
  VERBATIM)

add_executable(l4_image_quality_analytic l4_image_quality_analytic.cpp
                                         "${l4_build_info}")
target_include_directories(l4_image_quality_analytic PRIVATE "${build_info_dir}")
target_link_libraries(l4_image_quality_analytic PRIVATE sagitta::core)
add_test(NAME l4_image_quality_analytic COMMAND l4_image_quality_analytic)

set(l5_build_info
    "${build_info_dir}/sagitta_l5_reference_design_analytic_build_info.hpp")
get_target_property(l5_sources sagitta_core SOURCES)
list(TRANSFORM l5_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND l5_sources
     "${CMAKE_CURRENT_SOURCE_DIR}/l5_reference_design_analytic.cpp")
list(JOIN l5_sources "|" l5_sources_arg)

add_custom_command(
  OUTPUT "${l5_build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${l5_build_info}" "-DSOURCES=${l5_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for l5_reference_design_analytic"
  VERBATIM)

add_executable(l5_reference_design_analytic l5_reference_design_analytic.cpp
                                            "${l5_build_info}")
target_include_directories(l5_reference_design_analytic
                           PRIVATE "${build_info_dir}")
target_link_libraries(l5_reference_design_analytic PRIVATE sagitta::core)
add_test(NAME l5_reference_design_analytic COMMAND l5_reference_design_analytic)

set(l6_build_info
    "${build_info_dir}/sagitta_l6_plano_curvature_analytic_build_info.hpp")
get_target_property(l6_sources sagitta_core SOURCES)
list(TRANSFORM l6_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND l6_sources
     "${CMAKE_CURRENT_SOURCE_DIR}/l6_plano_curvature_analytic.cpp")
list(JOIN l6_sources "|" l6_sources_arg)

add_custom_command(
  OUTPUT "${l6_build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${l6_build_info}" "-DSOURCES=${l6_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for l6_plano_curvature_analytic"
  VERBATIM)

add_executable(l6_plano_curvature_analytic l6_plano_curvature_analytic.cpp
                                           "${l6_build_info}")
target_include_directories(l6_plano_curvature_analytic
                           PRIVATE "${build_info_dir}")
target_link_libraries(l6_plano_curvature_analytic PRIVATE sagitta::core)
add_test(NAME l6_plano_curvature_analytic COMMAND l6_plano_curvature_analytic)

set(l8_build_info "${build_info_dir}/sagitta_l8_spot_viewer_build_info.hpp")
get_target_property(l8_sources sagitta_core SOURCES)
list(TRANSFORM l8_sources PREPEND "${PROJECT_SOURCE_DIR}/")
list(APPEND l8_sources "${CMAKE_CURRENT_SOURCE_DIR}/l8_spot_viewer.cpp")
list(JOIN l8_sources "|" l8_sources_arg)

add_custom_command(
  OUTPUT "${l8_build_info}"
  COMMAND
    "${CMAKE_COMMAND}" "-DCOMMANDS_FILE=${compile_commands}"
    "-DOUTPUT=${l8_build_info}" "-DSOURCES=${l8_sources_arg}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
    "-DCOMPILER_VERSION=${CMAKE_CXX_COMPILER_VERSION}"
    "-DBUILD_TYPE=$<CONFIG>" -P "${build_info_script}"
  DEPENDS ${build_info_depends}
  COMMENT "Recording compile commands for l8_spot_viewer"
  VERBATIM)

add_executable(l8_spot_viewer l8_spot_viewer.cpp "${l8_build_info}")
target_include_directories(l8_spot_viewer PRIVATE "${build_info_dir}")
target_link_libraries(l8_spot_viewer PRIVATE sagitta::core)
add_test(NAME l8_spot_viewer COMMAND l8_spot_viewer)

if(TARGET sagitta_metal)
  set(metal_info "${build_info_dir}/sagitta_metal_build_info.hpp")
  add_custom_command(
    OUTPUT "${metal_info}"
    COMMAND
      "${CMAKE_COMMAND}" "-DOUTPUT=${metal_info}"
      "-DGUARD=SAGITTA_METAL_BUILD_INFO_HPP" "-DNAMESPACE=sagitta_metal_build_info"
      "-DCOMPILER=${SAGITTA_METAL_VERSION}" "-DSDK=${SAGITTA_METAL_SDK}"
      "-DFP_FLAGS=${SAGITTA_METAL_FP_FLAGS}"
      "-DCOMPILE_COMMAND=${SAGITTA_METAL_COMPILE_COMMAND}"
      "-DLINK_COMMAND=${SAGITTA_METAL_LINK_COMMAND}" "-DBUILD_TYPE=$<CONFIG>" -P
      "${PROJECT_SOURCE_DIR}/cmake/write_gpu_build_info.cmake"
    DEPENDS "${PROJECT_SOURCE_DIR}/cmake/write_gpu_build_info.cmake"
    COMMENT "Recording Metal compiler and flags"
    VERBATIM)
  add_executable(m1_sphere_snell_parity_metal m1_sphere_snell_parity_metal.cpp
                                              "${metal_info}")
  target_include_directories(m1_sphere_snell_parity_metal PRIVATE "${build_info_dir}"
                                                                  "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(m1_sphere_snell_parity_metal PRIVATE sagitta::metal)
  add_dependencies(m1_sphere_snell_parity_metal sagitta_trace_sphere_metallib)
  add_test(NAME m1_sphere_snell_parity_metal COMMAND m1_sphere_snell_parity_metal)

  add_executable(l1_meridional_fan_parity_metal
                 l1_meridional_fan_parity_metal.cpp "${metal_info}")
  target_include_directories(l1_meridional_fan_parity_metal
                             PRIVATE "${build_info_dir}"
                                     "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(l1_meridional_fan_parity_metal PRIVATE sagitta::metal)
  add_dependencies(l1_meridional_fan_parity_metal sagitta_trace_sphere_metallib)
  add_test(NAME l1_meridional_fan_parity_metal
           COMMAND l1_meridional_fan_parity_metal)

  add_executable(l1_two_surface_fan_parity_metal
                 l1_two_surface_fan_parity_metal.cpp "${metal_info}")
  target_include_directories(l1_two_surface_fan_parity_metal
                             PRIVATE "${build_info_dir}"
                                     "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(l1_two_surface_fan_parity_metal PRIVATE sagitta::metal)
  add_dependencies(l1_two_surface_fan_parity_metal sagitta_trace_sphere_metallib)
  add_test(NAME l1_two_surface_fan_parity_metal
           COMMAND l1_two_surface_fan_parity_metal)

  add_executable(l7_trace_sphere_bench_metal l7_trace_sphere_bench_metal.cpp
                                             "${metal_info}")
  target_include_directories(l7_trace_sphere_bench_metal
                             PRIVATE "${build_info_dir}"
                                     "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(l7_trace_sphere_bench_metal PRIVATE sagitta::metal)
  add_dependencies(l7_trace_sphere_bench_metal sagitta_trace_sphere_metallib)
  add_test(NAME l7_trace_sphere_bench_metal COMMAND l7_trace_sphere_bench_metal)
endif()

if(TARGET sagitta_cuda)
  set(cuda_info "${build_info_dir}/sagitta_cuda_build_info.hpp")
  add_custom_command(
    OUTPUT "${cuda_info}"
    COMMAND
      "${CMAKE_COMMAND}" "-DOUTPUT=${cuda_info}" "-DGUARD=SAGITTA_CUDA_BUILD_INFO_HPP"
      "-DNAMESPACE=sagitta_cuda_build_info" "-DCOMPILER=${SAGITTA_CUDA_COMPILER_LABEL}"
      "-DSDK=${SAGITTA_CUDA_COMPILER_PATH}" "-DFP_FLAGS=${SAGITTA_CUDA_FP_FLAGS}"
      "-DCOMPILE_COMMAND=${SAGITTA_CUDA_FP_FLAGS}" "-DLINK_COMMAND=(none)"
      "-DBUILD_TYPE=$<CONFIG>" -P "${PROJECT_SOURCE_DIR}/cmake/write_gpu_build_info.cmake"
    DEPENDS "${PROJECT_SOURCE_DIR}/cmake/write_gpu_build_info.cmake"
    COMMENT "Recording CUDA compiler and flags"
    VERBATIM)
  add_executable(m1_sphere_snell_parity_cuda m1_sphere_snell_parity_cuda.cpp "${cuda_info}")
  target_include_directories(m1_sphere_snell_parity_cuda PRIVATE "${build_info_dir}"
                                                                 "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(m1_sphere_snell_parity_cuda PRIVATE sagitta::cuda)
  add_test(NAME m1_sphere_snell_parity_cuda COMMAND m1_sphere_snell_parity_cuda)

  add_executable(l1_meridional_fan_parity_cuda l1_meridional_fan_parity_cuda.cpp
                                               "${cuda_info}")
  target_include_directories(l1_meridional_fan_parity_cuda
                             PRIVATE "${build_info_dir}"
                                     "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(l1_meridional_fan_parity_cuda PRIVATE sagitta::cuda)
  add_test(NAME l1_meridional_fan_parity_cuda
           COMMAND l1_meridional_fan_parity_cuda)

  add_executable(l1_two_surface_fan_parity_cuda
                 l1_two_surface_fan_parity_cuda.cpp "${cuda_info}")
  target_include_directories(l1_two_surface_fan_parity_cuda
                             PRIVATE "${build_info_dir}"
                                     "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(l1_two_surface_fan_parity_cuda PRIVATE sagitta::cuda)
  add_test(NAME l1_two_surface_fan_parity_cuda
           COMMAND l1_two_surface_fan_parity_cuda)

  add_executable(l7_trace_sphere_bench_cuda l7_trace_sphere_bench_cuda.cpp
                                            "${cuda_info}")
  target_include_directories(l7_trace_sphere_bench_cuda
                             PRIVATE "${build_info_dir}"
                                     "${CMAKE_CURRENT_SOURCE_DIR}")
  target_link_libraries(l7_trace_sphere_bench_cuda PRIVATE sagitta::cuda)
  add_test(NAME l7_trace_sphere_bench_cuda COMMAND l7_trace_sphere_bench_cuda)
endif()
