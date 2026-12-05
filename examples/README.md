# C++ examples for the C++ Low-Level Design site

Every code sample on the site that is labeled Verified, Compiled, or Flawed
comes from these files.

## Requirements

- CMake 3.21 or later
- `make` for the presets, which use the "Unix Makefiles" generator. Without
  presets you can choose another generator, for example `-G Ninja`.
- A C++20 compiler. The recorded validation runs use GCC 11.4 and Clang 14;
  other recent versions should work but are not checked.

## Build and test

With CMake presets (GCC shown; use `clang-debug` for Clang):

    cmake --preset gcc-debug
    cmake --build --preset gcc-debug
    ctest --preset gcc-debug

Without presets:

    cmake -S . -B build/manual -DCMAKE_BUILD_TYPE=Debug   # add -G Ninja to use Ninja
    cmake --build build/manual
    ctest --test-dir build/manual --output-on-failure

Run one example, for example the ORI-05 smoke example:

    ./build/gcc-debug/orientation/hello-design/hello_design

## Layout

- `support/` — the small assertion test harness (`lld_test.hpp`).
- `cmake/` — `lld_add_example()` and `lld_add_test()` helpers.
- `<section>/<topic>/<example>/` — one example: sources, `test_*.cpp`,
  `expected_output.txt`, and `example.json`.
- `flawed/` — intentionally flawed code shown in lessons. It is compiled but
  never run as a test. Do not copy it.
