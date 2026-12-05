add_library(patterns_adapter_lib STATIC oldpay.cpp payments.cpp checkout.cpp oldpay_adapter.cpp before.cpp)
target_include_directories(patterns_adapter_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(patterns_adapter SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(patterns_adapter PRIVATE patterns_adapter_lib)

lld_add_test(patterns_adapter_tests SOURCES test_payments.cpp)
target_link_libraries(patterns_adapter_tests PRIVATE patterns_adapter_lib)
