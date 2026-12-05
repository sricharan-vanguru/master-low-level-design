# CS-17 in-memory file system, built in steps. Each step is the whole
# program at that point in the study, and is built and tested on its own.
#   step-1  files and directories as one Node type holding a std::variant,
#           a tree of unique_ptr, path resolution, mkdir, ls, write, read,
#           mv, rm, every refusal with a reason and no partial changes
#   step-2  change: sizes and quotas, and search by name
set(cs_fs_sources_1 file_system.cpp path.cpp)
set(cs_fs_sources_2 ${cs_fs_sources_1} pattern.cpp)
foreach(step IN ITEMS 1 2)
  list(TRANSFORM cs_fs_sources_${step} PREPEND step-${step}/ OUTPUT_VARIABLE sources)
  add_library(cs_fs_step${step} STATIC ${sources})
  target_include_directories(cs_fs_step${step} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/step-${step})
  lld_add_test(cs_fs_step${step}_tests
    SOURCES step-${step}/tests/test_step${step}.cpp LABELS unit)
  target_link_libraries(cs_fs_step${step}_tests PRIVATE cs_fs_step${step})
  lld_add_example(cs_fs_step${step}_demo SOURCES step-${step}/main.cpp
    EXPECTED_OUTPUT step-${step}/expected_output.txt)
  target_link_libraries(cs_fs_step${step}_demo PRIVATE cs_fs_step${step})
endforeach()
