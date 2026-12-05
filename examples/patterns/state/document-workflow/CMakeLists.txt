add_library(patterns_state_lib STATIC
    before.cpp document_state.cpp states.cpp document.cpp variant_form.cpp)
target_include_directories(patterns_state_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(patterns_state SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(patterns_state PRIVATE patterns_state_lib)

lld_add_test(patterns_state_tests SOURCES test_workflow.cpp)
target_link_libraries(patterns_state_tests PRIVATE patterns_state_lib)
