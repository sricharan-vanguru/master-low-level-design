# PRC-08 task 3, start code: raw owning pointers and manual delete. Its
# characterization tests are built here and again, unchanged, against the
# solution.
lld_add_test(prc_refactor_playlist_start_tests SOURCES tests/characterization.cpp LABELS unit)
target_include_directories(prc_refactor_playlist_start_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
