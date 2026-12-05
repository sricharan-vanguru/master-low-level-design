# A legacy price function refactored in steps, with each version kept so
# the steps can be compared. A golden-master test checks that every
# refactoring step prints exactly what the first testable version
# printed, over 3,456 inputs; the last step changes behaviour on purpose
# and has its own recording.
add_library(tst_pricing_versions STATIC
  legacy/pricing.cpp v1/pricing.cpp v2/pricing.cpp v3/pricing.cpp v4/pricing.cpp v5/pricing.cpp)
target_include_directories(tst_pricing_versions PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_library(tst_pricing_golden STATIC tests/golden.cpp)
target_include_directories(tst_pricing_golden PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/tests)

lld_add_example(tst_pricing_demo SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(tst_pricing_demo PRIVATE tst_pricing_versions)

# Not a test: prints a version's lines, to record a golden file.
add_executable(tst_pricing_record_golden record_golden.cpp)
target_link_libraries(tst_pricing_record_golden PRIVATE tst_pricing_versions tst_pricing_golden)

lld_add_test(tst_pricing_golden_tests SOURCES tests/test_golden.cpp LABELS unit)
target_link_libraries(tst_pricing_golden_tests PRIVATE tst_pricing_versions tst_pricing_golden)
target_compile_definitions(tst_pricing_golden_tests
  PRIVATE GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests")

lld_add_test(tst_pricing_rule_tests SOURCES tests/test_rules.cpp LABELS unit)
target_link_libraries(tst_pricing_rule_tests PRIVATE tst_pricing_versions)
