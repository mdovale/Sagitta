# CTest passes a test whose command exits 0 and fails any other exit code.

# The header records the compile command of every glass_core source and of
# the test itself, so the output names the flags that produced it.
set(build_info_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(build_info "${build_info_dir}/glass_build_info.hpp")
set(compile_commands "${PROJECT_BINARY_DIR}/compile_commands.json")
set(build_info_script "${PROJECT_SOURCE_DIR}/cmake/write_build_info.cmake")

get_target_property(recorded_sources glass_core SOURCES)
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
target_link_libraries(m0_sphere_snell_analytic PRIVATE glass::core)
add_test(NAME m0_sphere_snell_analytic COMMAND m0_sphere_snell_analytic)
