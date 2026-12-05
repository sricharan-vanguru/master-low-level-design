# Small pairs of flawed and fixed code, one pair for each design smell.
# Each fix is a refactoring, so the tests check that each pair agrees
# wherever the flawed version was right, and show where it was not.
lld_add_test(tst_smells_tests SOURCES tests/test_pairs.cpp LABELS unit)
target_include_directories(tst_smells_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
