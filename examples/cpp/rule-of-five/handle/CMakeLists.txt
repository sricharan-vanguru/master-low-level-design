add_library(rule5_handle_lib STATIC connection_api.cpp handle.cpp)
target_include_directories(rule5_handle_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(rule5_handle SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(rule5_handle PRIVATE rule5_handle_lib)

lld_add_test(rule5_handle_tests SOURCES test_handle.cpp)
target_link_libraries(rule5_handle_tests PRIVATE rule5_handle_lib)
