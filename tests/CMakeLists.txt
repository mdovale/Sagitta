# CTest passes a test whose command exits 0 and fails any other exit code.

add_executable(m0_sphere_snell_analytic m0_sphere_snell_analytic.cpp)
target_link_libraries(m0_sphere_snell_analytic PRIVATE glass::core)
add_test(NAME m0_sphere_snell_analytic COMMAND m0_sphere_snell_analytic)
