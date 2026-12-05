add_library(raii_file_lib STATIC file.cpp)
target_include_directories(raii_file_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(raii_file_handle SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(raii_file_handle PRIVATE raii_file_lib)

lld_add_test(raii_file_handle_tests SOURCES test_raii.cpp)
target_link_libraries(raii_file_handle_tests PRIVATE raii_file_lib)
