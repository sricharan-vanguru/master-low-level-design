# CS-09 expense sharing, built in steps. Each step is the whole program at
# that point in the study, and is built and tested on its own.
#   step-1  a group, equal, exact, and percent splits in integer cents with
#           one rounding rule, validation, balances, and settling up
#   step-2  change: expenses in several currencies at fixed rates
set(cs_split_sources_1 group.cpp split.cpp)
set(cs_split_sources_2 ${cs_split_sources_1} currency.cpp)
foreach(step IN ITEMS 1 2)
  list(TRANSFORM cs_split_sources_${step} PREPEND step-${step}/ OUTPUT_VARIABLE sources)
  add_library(cs_split_step${step} STATIC ${sources})
  target_include_directories(cs_split_step${step} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/step-${step})
  lld_add_test(cs_split_step${step}_tests
    SOURCES step-${step}/tests/test_step${step}.cpp LABELS unit)
  target_link_libraries(cs_split_step${step}_tests PRIVATE cs_split_step${step})
  lld_add_example(cs_split_step${step}_demo SOURCES step-${step}/main.cpp
    EXPECTED_OUTPUT step-${step}/expected_output.txt)
  target_link_libraries(cs_split_step${step}_demo PRIVATE cs_split_step${step})
endforeach()
