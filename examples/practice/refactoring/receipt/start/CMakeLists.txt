# PRC-08 task 1, start code: one long receipt function. Its characterization
# tests are built here and again, unchanged, against the solution.
lld_add_test(prc_refactor_receipt_start_tests SOURCES tests/characterization.cpp LABELS unit)
target_include_directories(prc_refactor_receipt_start_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
