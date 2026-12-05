# The reworked versions of seven PRC-06 snippets, one header each, with tests
# that check each one behaves as its comments say.
lld_add_test(prc_smell_fixed_tests SOURCES tests/test_fixed.cpp LABELS unit)
target_include_directories(prc_smell_fixed_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
