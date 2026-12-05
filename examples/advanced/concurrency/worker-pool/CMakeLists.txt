# A fixed pool of worker threads: jobs return their results and
# exceptions through std::future, long jobs are asked to stop through a
# std::stop_token, and shutdown either finishes or discards queued jobs
# before joining every worker.
find_package(Threads REQUIRED)

add_library(adv_worker_pool STATIC worker_pool.cpp)
target_include_directories(adv_worker_pool PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(adv_worker_pool PUBLIC Threads::Threads)

lld_add_example(adv_worker_pool_demo SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(adv_worker_pool_demo PRIVATE adv_worker_pool)

lld_add_test(adv_worker_pool_tests SOURCES tests/test_worker_pool.cpp LABELS concurrency)
target_link_libraries(adv_worker_pool_tests PRIVATE adv_worker_pool)
