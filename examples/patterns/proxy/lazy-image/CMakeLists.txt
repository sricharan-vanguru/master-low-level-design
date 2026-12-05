add_library(patterns_proxy_lib STATIC image.cpp memory_store.cpp lazy_image.cpp gallery.cpp before.cpp)
target_include_directories(patterns_proxy_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(patterns_proxy SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(patterns_proxy PRIVATE patterns_proxy_lib)

lld_add_test(patterns_proxy_tests SOURCES test_proxy.cpp)
target_link_libraries(patterns_proxy_tests PRIVATE patterns_proxy_lib)
