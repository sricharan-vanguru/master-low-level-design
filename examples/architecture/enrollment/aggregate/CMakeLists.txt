# The domain: two aggregates, their value objects and events, and the
# domain service that needs both. Nothing here knows about storage.
add_library(arch_agg_domain STATIC
  domain/ids.cpp domain/course.cpp domain/student_load.cpp domain/registrar.cpp)
target_include_directories(arch_agg_domain PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/domain)

# The application layer: use cases, storage in maps, and event handling.
add_library(arch_agg_app STATIC app/registry.cpp app/commands.cpp)
target_include_directories(arch_agg_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/app)
target_link_libraries(arch_agg_app PUBLIC arch_agg_domain)

lld_add_example(arch_enrollment_aggregate SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(arch_enrollment_aggregate PRIVATE arch_agg_app)

lld_add_test(arch_agg_ids_tests SOURCES tests/test_ids.cpp)
target_link_libraries(arch_agg_ids_tests PRIVATE arch_agg_domain)

lld_add_test(arch_agg_course_tests SOURCES tests/test_course.cpp)
target_link_libraries(arch_agg_course_tests PRIVATE arch_agg_domain)

lld_add_test(arch_agg_registrar_tests SOURCES tests/test_registrar.cpp)
target_link_libraries(arch_agg_registrar_tests PRIVATE arch_agg_domain)

lld_add_test(arch_agg_registry_tests SOURCES tests/test_registry.cpp)
target_link_libraries(arch_agg_registry_tests PRIVATE arch_agg_app)
