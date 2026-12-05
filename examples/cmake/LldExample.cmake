# Helpers for registering examples and tests (docs/technical-plan.md §6).
#
# lld_add_example(<name> SOURCES <files...> [EXPECTED_OUTPUT <file>] [LABELS <labels...>])
#   Builds a runnable example. With EXPECTED_OUTPUT, CTest runs it and
#   compares stdout byte-for-byte with that file.
#
# lld_add_test(<name> SOURCES <files...> [LABELS <labels...>])
#   Builds a test executable linked with the lld_test harness.
#
# lld_add_output_test(<target> EXPECTED_OUTPUT <file>)
#   Registers <target>.output for an executable defined elsewhere (for an
#   example whose CMakeLists.txt must stay plain CMake). <file> is relative
#   to the calling directory.

set(LLD_COMPARE_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/CompareOutput.cmake")

function(lld_add_example name)
  cmake_parse_arguments(ARG "" "EXPECTED_OUTPUT" "SOURCES;LABELS" ${ARGN})
  add_executable(${name} ${ARG_SOURCES})
  if(ARG_EXPECTED_OUTPUT)
    add_test(NAME ${name}.output
      COMMAND ${CMAKE_COMMAND}
        -DEXE=$<TARGET_FILE:${name}>
        -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/${ARG_EXPECTED_OUTPUT}
        -P ${LLD_COMPARE_SCRIPT})
    set_tests_properties(${name}.output PROPERTIES LABELS "example;${ARG_LABELS}" TIMEOUT 120)
  endif()
endfunction()

function(lld_add_test name)
  cmake_parse_arguments(ARG "" "" "SOURCES;LABELS" ${ARGN})
  add_executable(${name} ${ARG_SOURCES})
  target_link_libraries(${name} PRIVATE lld_test_main)
  add_test(NAME ${name} COMMAND ${name})
  # A deadlocked test hangs; the timeout turns the hang into a failure.
  set_tests_properties(${name} PROPERTIES LABELS "test;${ARG_LABELS}" TIMEOUT 120)
endfunction()

function(lld_add_output_test target)
  cmake_parse_arguments(ARG "" "EXPECTED_OUTPUT" "" ${ARGN})
  add_test(NAME ${target}.output
    COMMAND ${CMAKE_COMMAND}
      -DEXE=$<TARGET_FILE:${target}>
      -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/${ARG_EXPECTED_OUTPUT}
      -P ${LLD_COMPARE_SCRIPT})
  set_tests_properties(${target}.output PROPERTIES LABELS "example" TIMEOUT 120)
endfunction()
