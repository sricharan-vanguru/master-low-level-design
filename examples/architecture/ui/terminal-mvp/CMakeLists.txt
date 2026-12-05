# One model and the same screen, built three ways: MVC, MVP, and MVVM.
# The model and the screen's words are shared; each version is its own
# library, so none can use another's classes.
add_library(arch_ui_core STATIC model/roster.cpp text/screen_text.cpp)
target_include_directories(arch_ui_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/ui ${CMAKE_CURRENT_SOURCE_DIR}/model ${CMAKE_CURRENT_SOURCE_DIR}/text)
target_link_libraries(arch_ui_core PUBLIC arch_agg_domain)

foreach(version mvc mvp mvvm)
  add_library(arch_ui_${version} STATIC ${version}/${version}.cpp)
  target_include_directories(arch_ui_${version} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/${version})
  target_link_libraries(arch_ui_${version} PUBLIC arch_ui_core)
endforeach()

lld_add_example(arch_ui_terminal SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(arch_ui_terminal PRIVATE arch_ui_mvc arch_ui_mvp arch_ui_mvvm)

lld_add_test(arch_ui_signal_tests SOURCES tests/test_signal.cpp)
target_link_libraries(arch_ui_signal_tests PRIVATE arch_ui_core)
lld_add_test(arch_ui_mvc_tests SOURCES tests/test_mvc.cpp)
target_link_libraries(arch_ui_mvc_tests PRIVATE arch_ui_mvc)
lld_add_test(arch_ui_mvp_tests SOURCES tests/test_presenter.cpp)
target_link_libraries(arch_ui_mvp_tests PRIVATE arch_ui_mvp)
lld_add_test(arch_ui_mvvm_tests SOURCES tests/test_view_model.cpp)
target_link_libraries(arch_ui_mvvm_tests PRIVATE arch_ui_mvvm)
