add_library(patterns_idioms_lib STATIC raii.cpp table.cpp cell.cpp row_format.cpp)
target_include_directories(patterns_idioms_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(patterns_idioms SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(patterns_idioms PRIVATE patterns_idioms_lib)

lld_add_test(patterns_idioms_tests SOURCES test_idioms.cpp)
target_link_libraries(patterns_idioms_tests PRIVATE patterns_idioms_lib)
