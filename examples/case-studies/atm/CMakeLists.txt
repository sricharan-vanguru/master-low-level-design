# CS-07 ATM workflow, built in steps. Each step is the whole program at
# that point in the study, and is built and tested on its own.
#   step-1  card, PIN through a sealed PIN block, balance, withdrawal with
#           a hold, a write-ahead journal, settling after a restart
#   step-2  change: a daily limit and deposits
set(cs_atm_sources_1 atm.cpp fake_bank.cpp journal.cpp pin.cpp)
set(cs_atm_sources_2 ${cs_atm_sources_1})
foreach(step IN ITEMS 1 2)
  list(TRANSFORM cs_atm_sources_${step} PREPEND step-${step}/ OUTPUT_VARIABLE sources)
  add_library(cs_atm_step${step} STATIC ${sources})
  target_include_directories(cs_atm_step${step} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/step-${step})
  lld_add_test(cs_atm_step${step}_tests
    SOURCES step-${step}/tests/test_step${step}.cpp LABELS unit)
  target_link_libraries(cs_atm_step${step}_tests PRIVATE cs_atm_step${step})
  lld_add_example(cs_atm_step${step}_demo SOURCES step-${step}/main.cpp
    EXPECTED_OUTPUT step-${step}/expected_output.txt)
  target_link_libraries(cs_atm_step${step}_demo PRIVATE cs_atm_step${step})
endforeach()
