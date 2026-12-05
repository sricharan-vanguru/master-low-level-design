add_library(principles_tax_lib STATIC line.cpp before.cpp rate_rules.cpp tax_calculator.cpp)
target_include_directories(principles_tax_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(principles_tax SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(principles_tax PRIVATE principles_tax_lib)

lld_add_test(principles_tax_tests SOURCES test_tax.cpp)
target_link_libraries(principles_tax_tests PRIVATE principles_tax_lib)
