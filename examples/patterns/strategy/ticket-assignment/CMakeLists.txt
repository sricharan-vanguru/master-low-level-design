add_library(patterns_strategy_lib STATIC
    desk_types.cpp before.cpp rules.cpp help_desk.cpp function_form.cpp)
target_include_directories(patterns_strategy_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(patterns_strategy SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(patterns_strategy PRIVATE patterns_strategy_lib)

lld_add_test(patterns_strategy_tests SOURCES test_assignment.cpp)
target_link_libraries(patterns_strategy_tests PRIVATE patterns_strategy_lib)
