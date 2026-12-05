add_library(patterns_chain_lib STATIC ticket.cpp handler.cpp handlers.cpp desk.cpp rule_desk.cpp before.cpp)
target_include_directories(patterns_chain_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(patterns_chain SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(patterns_chain PRIVATE patterns_chain_lib)

lld_add_test(patterns_chain_tests SOURCES test_chain.cpp)
target_link_libraries(patterns_chain_tests PRIVATE patterns_chain_lib)
