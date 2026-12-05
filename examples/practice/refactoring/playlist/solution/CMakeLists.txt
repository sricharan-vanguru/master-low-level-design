# PRC-08 task 3, reference solution. The characterization tests are the same
# source file as the start code's; only the header they include differs.
set(start_tests ${CMAKE_CURRENT_SOURCE_DIR}/../start/tests/characterization.cpp)
lld_add_test(prc_refactor_playlist_solution_tests SOURCES ${start_tests} LABELS unit)
target_include_directories(prc_refactor_playlist_solution_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
lld_add_test(prc_refactor_playlist_ownership_tests SOURCES tests/test_ownership.cpp LABELS unit)
target_include_directories(prc_refactor_playlist_ownership_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
