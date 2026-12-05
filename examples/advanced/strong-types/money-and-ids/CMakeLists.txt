# Strong types for ids, money, quantities, and discounts, with an invoice
# whose API cannot be called with its ids swapped, and compile-time checks
# that misuse does not compile.
add_library(adv_money STATIC money.cpp invoice.cpp)
target_include_directories(adv_money PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(adv_money_and_ids SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(adv_money_and_ids PRIVATE adv_money)

lld_add_test(adv_money_tests SOURCES tests/test_money.cpp tests/test_invoice.cpp)
target_link_libraries(adv_money_tests PRIVATE adv_money)

lld_add_test(adv_money_compile_checks SOURCES tests/compile_checks.cpp)
target_link_libraries(adv_money_compile_checks PRIVATE adv_money)
