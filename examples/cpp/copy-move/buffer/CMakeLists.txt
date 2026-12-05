lld_add_example(copymove_buffer SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_include_directories(copymove_buffer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(copymove_exercise SOURCES exercise.cpp EXPECTED_OUTPUT exercise_output.txt)
target_include_directories(copymove_exercise PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_test(copymove_buffer_tests SOURCES test_buffer.cpp)
target_include_directories(copymove_buffer_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
