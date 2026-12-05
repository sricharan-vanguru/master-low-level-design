add_library(classes_book_lib STATIC book.cpp)
target_include_directories(classes_book_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(classes_book SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(classes_book PRIVATE classes_book_lib)

lld_add_test(classes_book_tests SOURCES test_book.cpp)
target_link_libraries(classes_book_tests PRIVATE classes_book_lib)
