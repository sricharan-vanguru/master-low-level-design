# Report plugins with a static registry. The plugin API is a header-only
# library; each plugin is its own library that sees only that API; the
# host lists the plugins once and owns the instances.
add_library(arch_report_api INTERFACE)
target_include_directories(arch_report_api INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/report_api)

foreach(plugin text_report csv_report markdown_report)
  add_library(arch_plugin_${plugin} STATIC plugins/${plugin}.cpp)
  target_include_directories(arch_plugin_${plugin} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/plugins)
  target_link_libraries(arch_plugin_${plugin} PUBLIC arch_report_api)
endforeach()

add_library(arch_report_host STATIC host/registry.cpp host/export_roster.cpp host/builtin_plugins.cpp)
target_include_directories(arch_report_host PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/host)
target_link_libraries(arch_report_host
  PUBLIC arch_report_api arch_agg_domain
  PRIVATE arch_plugin_text_report arch_plugin_csv_report arch_plugin_markdown_report)

lld_add_example(arch_report_plugins SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(arch_report_plugins PRIVATE arch_report_host arch_plugin_csv_report)

lld_add_test(arch_report_registry_tests SOURCES tests/test_registry.cpp)
target_link_libraries(arch_report_registry_tests PRIVATE arch_report_host)
lld_add_test(arch_report_plugin_tests SOURCES tests/test_plugins.cpp)
target_link_libraries(arch_report_plugin_tests
  PRIVATE arch_plugin_text_report arch_plugin_csv_report arch_plugin_markdown_report)
lld_add_test(arch_report_export_tests SOURCES tests/test_export.cpp)
target_link_libraries(arch_report_export_tests PRIVATE arch_report_host arch_plugin_markdown_report)
