# The store and its transactions are header-only templates; billing has
# its own aggregate and its own store; the application owns every
# transaction.
add_library(arch_tx_store INTERFACE)
target_include_directories(arch_tx_store INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/store)

add_library(arch_tx_billing STATIC billing/account.cpp)
target_include_directories(arch_tx_billing PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/billing)
target_link_libraries(arch_tx_billing PUBLIC arch_agg_domain)

add_library(arch_tx_app STATIC app/enrollment_app.cpp)
target_include_directories(arch_tx_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/app)
target_link_libraries(arch_tx_app PUBLIC arch_tx_store arch_tx_billing arch_agg_domain)

lld_add_example(arch_enrollment_transactions SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(arch_enrollment_transactions PRIVATE arch_tx_app)

lld_add_test(arch_tx_store_tests SOURCES tests/test_store.cpp)
target_link_libraries(arch_tx_store_tests PRIVATE arch_tx_app)

lld_add_test(arch_tx_registrar_tests SOURCES tests/test_registrar.cpp)
target_link_libraries(arch_tx_registrar_tests PRIVATE arch_tx_app)

lld_add_test(arch_tx_relay_tests SOURCES tests/test_relay.cpp)
target_link_libraries(arch_tx_relay_tests PRIVATE arch_tx_app)
