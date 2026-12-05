add_library(patterns_command_lib STATIC
    text_buffer.cpp before.cpp commands.cpp editor.cpp function_form.cpp)
target_include_directories(patterns_command_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(patterns_command SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(patterns_command PRIVATE patterns_command_lib)

lld_add_test(patterns_command_tests SOURCES test_editor.cpp)
target_link_libraries(patterns_command_tests PRIVATE patterns_command_lib)
