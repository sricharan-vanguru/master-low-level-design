add_library(patterns_bridge_lib STATIC canvas.cpp shapes.cpp before.cpp)
target_include_directories(patterns_bridge_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(patterns_bridge SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(patterns_bridge PRIVATE patterns_bridge_lib)

lld_add_test(patterns_bridge_tests SOURCES test_shapes.cpp)
target_link_libraries(patterns_bridge_tests PRIVATE patterns_bridge_lib)
