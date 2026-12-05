# PRC-08 task 2, start code: parsing welded to a file. Its characterization
# tests are built here and again, unchanged, against the solution.
lld_add_test(prc_refactor_sensor_start_tests SOURCES tests/characterization.cpp LABELS unit)
target_include_directories(prc_refactor_sensor_start_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
