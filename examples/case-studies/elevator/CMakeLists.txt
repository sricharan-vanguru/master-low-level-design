# CS-12 elevator system, built in steps. Each step is the whole program at
# that point in the study, and is built and tested on its own.
#   step-1  cars as state machines, collective control, a dispatch rule
#           chosen per building, a discrete-time simulation
#   step-2  change: express cars and maintenance mode
set(cs_lift_sources car.cpp dispatch.cpp building.cpp)
foreach(step IN ITEMS 1 2)
  list(TRANSFORM cs_lift_sources PREPEND step-${step}/ OUTPUT_VARIABLE sources)
  add_library(cs_lift_step${step} STATIC ${sources})
  target_include_directories(cs_lift_step${step} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/step-${step})
  lld_add_test(cs_lift_step${step}_tests
    SOURCES step-${step}/tests/test_step${step}.cpp LABELS unit)
  target_link_libraries(cs_lift_step${step}_tests PRIVATE cs_lift_step${step})
  lld_add_example(cs_lift_step${step}_demo SOURCES step-${step}/main.cpp
    EXPECTED_OUTPUT step-${step}/expected_output.txt)
  target_link_libraries(cs_lift_step${step}_demo PRIVATE cs_lift_step${step})
endforeach()
