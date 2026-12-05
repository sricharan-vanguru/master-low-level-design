# The first iteration is compiled, never linked into anything or run.
add_library(modeling_concepts_first OBJECT first_iteration.cpp)

add_library(modeling_concepts_lib STATIC tickets.cpp)
target_include_directories(modeling_concepts_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(modeling_concepts SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(modeling_concepts PRIVATE modeling_concepts_lib)

lld_add_test(modeling_concepts_tests SOURCES test_tickets.cpp)
target_link_libraries(modeling_concepts_tests PRIVATE modeling_concepts_lib)
