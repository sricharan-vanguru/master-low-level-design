# A bounded queue whose overflow policy (block, reject, or drop the
# oldest) is chosen when it is made, and a counting semaphore wrapped in
# RAII permits that limits how many threads use a scarce resource.
find_package(Threads REQUIRED)

add_library(adv_bounded_queue INTERFACE)
target_include_directories(adv_bounded_queue INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(adv_bounded_queue INTERFACE Threads::Threads)

lld_add_example(adv_bounded_queue_demo SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(adv_bounded_queue_demo PRIVATE adv_bounded_queue)

lld_add_test(adv_bounded_queue_tests SOURCES tests/test_bounded_queue.cpp LABELS concurrency)
target_link_libraries(adv_bounded_queue_tests PRIVATE adv_bounded_queue)
