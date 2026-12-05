# C++ validation

How the C++ examples are built and tested, and how the labels on the site
are derived from the results. Installing the compilers is in
[SETUP.md](../SETUP.md) §1 and §6; [examples/README.md](../examples/README.md)
has the plain CMake commands. Decisions: C++20 with GCC 11.4 and Clang 14
(D-003), the in-repo test harness (D-004).

## 1. Layout of `examples/`

| Path                           | Contents                                                                                                 |
| ------------------------------ | -------------------------------------------------------------------------------------------------------- |
| `CMakeLists.txt`               | C++20, no extensions, `-Wall -Wextra -Wpedantic -Werror` for every target; adds each section directory.  |
| `CMakePresets.json`            | The four presets (section 2).                                                                            |
| `cmake/LldExample.cmake`       | `lld_add_example()`, `lld_add_test()`, `lld_add_output_test()`.                                          |
| `cmake/CompareOutput.cmake`    | Runs a program and fails unless it exits 0 and its stdout equals `expected_output.txt` byte for byte.    |
| `support/`                     | The dependency-free harness `lld_test.hpp` and its `main`.                                               |
| `<section>/<topic>/<example>/` | One example: sources, `test_*.cpp`, `expected_output.txt`, `example.json`, `CMakeLists.txt`.             |
| `flawed/`                      | Intentionally flawed code. Compiled, so the page shows code that really builds, but never run as a test. |
| `validation-report.json`       | The recorded results (section 5). Kept with the sources; the site build reads it.                        |
| `build/<preset>/`              | Build output (ignored; several GB once all presets are built).                                           |

Article snippets are marked in the sources with `// [snippet:name]` and
`// [/snippet:name]`.

### `example.json`

```json
{
  "id": "principles/coupling/invoice",
  "pages": ["PRN-02"],
  "kind": "runnable",
  "tests": ["principles_invoice.output", "principles_invoice_tests"],
  "notes": "What the example shows."
}
```

- `kind`: `runnable` (has an output test), `tested` (tests only),
  `compile-only`, or `flawed`.
- `tests`: the CTest names that must pass for the Verified label.
- `pages` and `notes` are for people; no check reads them. No check
  validates `kind` either (known issue in docs/progress.md).

## 2. Presets

| Preset        | Compiler  | Flags                                                    | Tests run                         |
| ------------- | --------- | -------------------------------------------------------- | --------------------------------- |
| `gcc-debug`   | `g++`     | Debug                                                    | all                               |
| `clang-debug` | `clang++` | Debug                                                    | all                               |
| `asan-ubsan`  | `clang++` | `-fsanitize=address,undefined -fno-sanitize-recover=all` | all                               |
| `tsan`        | `clang++` | `-fsanitize=thread`                                      | only tests labelled `concurrency` |

The presets call `g++` and `clang++` by those names; SETUP.md §1 shows how
to point them at the tested versions.

## 3. CTest labels

- `example`: output-comparison tests (`<name>.output`) from
  `lld_add_example(... EXPECTED_OUTPUT ...)` and `lld_add_output_test()`.
- `test`: harness tests from `lld_add_test()`.
- Extra labels given with `LABELS`: `unit`, `concurrency`, `stress`,
  `acceptance`, `contract`, `integration`, `property`, `loan-rules`. Only
  `concurrency` changes what runs (the `tsan` preset filters on it); the
  others are for selecting tests by hand, for example
  `ctest --preset gcc-debug -L unit`.
- Every test has a 120 s timeout, so a deadlock fails instead of hanging.

## 4. npm scripts

| Script                  | What it does                                                                                                  |
| ----------------------- | ------------------------------------------------------------------------------------------------------------- |
| `npm run cpp:configure` | Configure `gcc-debug` and `clang-debug`.                                                                      |
| `npm run cpp:build`     | Build both.                                                                                                   |
| `npm run cpp:test`      | Configure, build, and `ctest` both. Part of `npm run validate`.                                               |
| `npm run cpp:sanitize`  | Configure, build, and test `asan-ubsan`, then `tsan`. Not part of `validate`.                                 |
| `npm run cpp:report`    | All four presets; writes `examples/validation-report.json` (`scripts/cpp-report.ts`). Exits 1 on any failure. |

## 5. `validation-report.json`

```json
{
  "generatedAt": "<ISO date>",
  "standard": "C++20",
  "results": [
    {
      "preset": "gcc-debug",
      "compiler": "GNU 11.4.0",
      "tests": [{ "name": "...", "status": "run" }]
    }
  ]
}
```

The compiler is read from CMake's cache, and each test's status from
CTest's JUnit output (`run` means passed). The file is never edited by
hand. Run `npm run cpp:report` after changing any example, then rebuild the
site so the labels pick up the new results.

## 6. How pages use examples

- `<CodeFromExample example="principles/coupling/invoice" file="before.hpp" region="before" />`
  shows a snippet (or the whole file without `region`) with its label. The
  build fails if `example.json`, the file or the region is missing.
- `<ExampleOutput example="..." />` shows `expected_output.txt`.
- Hand-written blocks use `CodeLabel` instead
  ([content-authoring.md](content-authoring.md) §4).

## 7. What the labels mean

Computed by `exampleLabel()` in `src/lib/snippets.ts` from `example.json`
and the report. GCC and Clang means the `gcc-debug` and `clang-debug` runs.

| Label                | When                                                                                                      |
| -------------------- | --------------------------------------------------------------------------------------------------------- |
| Verified             | `kind` is `runnable` or `tested`, and every listed test has status `run` under both GCC and Clang.        |
| Compiled             | `kind` is `compile-only` and both runs are in the report. Output not tested.                              |
| Flawed (intentional) | `kind` is `flawed`, or a hand-written block marked `CodeLabel kind="flawed"`.                             |
| Illustrative         | A hand-written fragment (`CodeLabel kind="illustrative"`); not compiled on its own.                       |
| Not validated        | No report, a report without both GCC and Clang runs, no tests listed, or a listed test that did not pass. |

The label text shows the compilers, the standard and the report date. The
sanitizer presets do not affect the label; they are checked separately with
`npm run cpp:sanitize` or `npm run cpp:report`.

## 8. ThreadSanitizer and `vm.mmap_rnd_bits`

On kernels 6.5 and later (the default on Ubuntu 24.04), Clang 14's TSan can
stop with "unexpected memory mapping" before any test runs. The kernel's
address randomization uses more bits than this TSan version expects. A
workaround that lasts until the next reboot:

```sh
sudo sysctl vm.mmap_rnd_bits=28
```

This changes a system-wide security setting (less address randomization),
so set it only while running the `tsan` preset. Note the old value first
(`sysctl vm.mmap_rnd_bits`) and set it back, or reboot, afterwards.
