# Idempotency keys, retries with capped exponential backoff and jitter,
# and dropping repeated messages, against a stub payment provider that
# can lose replies on purpose.
add_library(adv_idempotent_payments STATIC fake_provider.cpp retry.cpp recent_ids.cpp)
target_include_directories(adv_idempotent_payments PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(adv_idempotent_payments_demo SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(adv_idempotent_payments_demo PRIVATE adv_idempotent_payments)

lld_add_test(adv_idempotent_payments_tests SOURCES tests/test_payments.cpp)
target_link_libraries(adv_idempotent_payments_tests PRIVATE adv_idempotent_payments)
