# Runs EXE and fails unless its exit code is 0 and stdout equals EXPECTED.
execute_process(COMMAND ${EXE} OUTPUT_VARIABLE actual RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "${EXE} exited with status ${status}")
endif()
file(READ ${EXPECTED} expected)
if(NOT actual STREQUAL expected)
  message(FATAL_ERROR "Output mismatch.\n--- expected ---\n${expected}\n--- actual ---\n${actual}")
endif()
