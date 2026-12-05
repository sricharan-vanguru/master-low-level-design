# A logger built from three policies (format, sink, locking) and a
# minimum level, each constrained by a concept and chosen at compile time.
add_library(adv_policy_logger STATIC policies.cpp)
target_include_directories(adv_policy_logger PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(adv_policy_logger_demo SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(adv_policy_logger_demo PRIVATE adv_policy_logger)

lld_add_test(adv_policy_logger_tests SOURCES tests/test_logger.cpp)
target_link_libraries(adv_policy_logger_tests PRIVATE adv_policy_logger)
