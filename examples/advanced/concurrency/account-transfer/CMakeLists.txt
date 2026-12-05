# Transfers between accounts, each with its own mutex, plus a ledger with
# another: two account locks taken together by std::scoped_lock, one lock
# order between the accounts and the ledger, and a listener that is
# called only after every lock is released.
find_package(Threads REQUIRED)

add_library(adv_bank STATIC bank.cpp)
target_include_directories(adv_bank PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(adv_bank PUBLIC Threads::Threads)

lld_add_example(adv_account_transfer SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(adv_account_transfer PRIVATE adv_bank)

lld_add_test(adv_bank_tests SOURCES tests/test_bank.cpp LABELS concurrency)
target_link_libraries(adv_bank_tests PRIVATE adv_bank)
