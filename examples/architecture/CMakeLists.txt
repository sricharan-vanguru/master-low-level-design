# Section 7: architecture. The enrollment examples run one script and
# must print the same text (docs/running-example-course-enrollment.md).
add_subdirectory(enrollment/v0-single-module)
add_subdirectory(enrollment/layered)
add_subdirectory(enrollment/modules)
add_subdirectory(enrollment/hexagonal)
add_subdirectory(enrollment/clean)
add_subdirectory(enrollment/composition-root)
add_subdirectory(enrollment/aggregate)
add_subdirectory(enrollment/repository)
add_subdirectory(enrollment/mapping)
add_subdirectory(enrollment/validation)
add_subdirectory(enrollment/transactions)
add_subdirectory(enrollment/events)
add_subdirectory(ui/terminal-mvp)
add_subdirectory(plugins/report-plugins)

add_test(NAME arch_enrollment_same_output
  COMMAND ${CMAKE_COMMAND} -E compare_files
    ${CMAKE_CURRENT_SOURCE_DIR}/enrollment/v0-single-module/expected_output.txt
    ${CMAKE_CURRENT_SOURCE_DIR}/enrollment/layered/expected_output.txt)
add_test(NAME arch_enrollment_modules_same_output
  COMMAND ${CMAKE_COMMAND} -E compare_files
    ${CMAKE_CURRENT_SOURCE_DIR}/enrollment/v0-single-module/expected_output.txt
    ${CMAKE_CURRENT_SOURCE_DIR}/enrollment/modules/expected_output.txt)
add_test(NAME arch_enrollment_hexagonal_same_output
  COMMAND ${CMAKE_COMMAND} -E compare_files
    ${CMAKE_CURRENT_SOURCE_DIR}/enrollment/v0-single-module/expected_output.txt
    ${CMAKE_CURRENT_SOURCE_DIR}/enrollment/hexagonal/expected_output.txt)
add_test(NAME arch_enrollment_clean_same_output
  COMMAND ${CMAKE_COMMAND} -E compare_files
    ${CMAKE_CURRENT_SOURCE_DIR}/enrollment/v0-single-module/expected_output.txt
    ${CMAKE_CURRENT_SOURCE_DIR}/enrollment/clean/expected_output.txt)
add_test(NAME arch_enrollment_composition_root_same_output
  COMMAND ${CMAKE_COMMAND} -E compare_files
    ${CMAKE_CURRENT_SOURCE_DIR}/enrollment/v0-single-module/expected_output.txt
    ${CMAKE_CURRENT_SOURCE_DIR}/enrollment/composition-root/expected_output.txt)
set_tests_properties(arch_enrollment_same_output arch_enrollment_modules_same_output
  arch_enrollment_hexagonal_same_output arch_enrollment_clean_same_output
  arch_enrollment_composition_root_same_output
  PROPERTIES LABELS "example")
