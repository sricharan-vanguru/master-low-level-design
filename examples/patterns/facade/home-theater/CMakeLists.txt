add_library(patterns_facade_lib STATIC devices.cpp theater.cpp before.cpp)
target_include_directories(patterns_facade_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(patterns_facade SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(patterns_facade PRIVATE patterns_facade_lib)

lld_add_test(patterns_facade_tests SOURCES test_theater.cpp)
target_link_libraries(patterns_facade_tests PRIVATE patterns_facade_lib)
