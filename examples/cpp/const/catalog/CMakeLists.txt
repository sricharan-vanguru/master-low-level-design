add_library(const_catalog_lib STATIC catalog.cpp)
target_include_directories(const_catalog_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(const_catalog SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(const_catalog PRIVATE const_catalog_lib)

lld_add_test(const_catalog_tests SOURCES test_catalog.cpp)
target_link_libraries(const_catalog_tests PRIVATE const_catalog_lib)
