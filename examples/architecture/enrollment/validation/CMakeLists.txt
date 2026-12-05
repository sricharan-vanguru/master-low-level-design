# The contract knows no domain types; the boundary turns request text
# into domain values; the application answers what needs stored data.
add_library(arch_val_contract STATIC api/contract.cpp)
target_include_directories(arch_val_contract PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/api)

add_library(arch_val_boundary STATIC boundary/requests.cpp)
target_include_directories(arch_val_boundary PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/boundary)
target_link_libraries(arch_val_boundary PUBLIC arch_val_contract arch_agg_domain)

add_library(arch_val_app STATIC app/enrollment_service.cpp app/handler.cpp)
target_include_directories(arch_val_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/app)
target_link_libraries(arch_val_app PUBLIC arch_val_boundary)

lld_add_example(arch_enrollment_validation SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(arch_enrollment_validation PRIVATE arch_val_app)

lld_add_test(arch_val_boundary_tests SOURCES tests/test_requests.cpp)
target_link_libraries(arch_val_boundary_tests PRIVATE arch_val_boundary)

lld_add_test(arch_val_service_tests SOURCES tests/test_service.cpp)
target_link_libraries(arch_val_service_tests PRIVATE arch_val_app)

lld_add_test(arch_val_handler_tests SOURCES tests/test_handler.cpp)
target_link_libraries(arch_val_handler_tests PRIVATE arch_val_app)
