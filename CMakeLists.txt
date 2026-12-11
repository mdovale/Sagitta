cmake_minimum_required(VERSION 3.20.4...4.5)

project(Glass LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Header-only until the first source file exists: an empty static library
# triggers a "no symbols" warning on macOS.
add_library(glass_core INTERFACE)
add_library(glass::core ALIAS glass_core)
target_compile_features(glass_core INTERFACE cxx_std_20)

enable_testing()
add_subdirectory(tests)
