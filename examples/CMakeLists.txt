cmake_minimum_required(VERSION 3.21)
project(lld_examples LANGUAGES CXX)

# C++20 baseline for every example (docs/decisions.md D-003).
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

enable_testing()
include(cmake/LldExample.cmake)

add_subdirectory(support)
add_subdirectory(orientation)
add_subdirectory(cpp)
add_subdirectory(flawed)
add_subdirectory(modeling)
add_subdirectory(requirements)
add_subdirectory(principles)
add_subdirectory(patterns)
add_subdirectory(architecture)
add_subdirectory(advanced)
add_subdirectory(testing)
add_subdirectory(case-studies)
add_subdirectory(practice)
