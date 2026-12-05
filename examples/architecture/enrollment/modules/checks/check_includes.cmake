# Fails if a source file under one of DIRS includes a header by a path
# that climbs out of a directory ("..") or by an absolute path. Include
# directories decide what each module can see; such paths bypass them.
#
# Usage: cmake "-DDIRS=<dir>;<dir>" -P check_includes.cmake

set(bad_count 0)
set(file_count 0)
foreach(dir IN LISTS DIRS)
  file(GLOB_RECURSE sources "${dir}/*.hpp" "${dir}/*.cpp")
  foreach(source IN LISTS sources)
    math(EXPR file_count "${file_count} + 1")
    file(STRINGS "${source}" includes REGEX "^[ \t]*#[ \t]*include[ \t]*[\"<]")
    foreach(line IN LISTS includes)
      string(REGEX MATCH "[\"<]([^\">]*)" path "${line}")
      set(path "${CMAKE_MATCH_1}")
      if(path MATCHES "(^|/)\\.\\.(/|$)" OR path MATCHES "^/")
        message(SEND_ERROR "bad include in ${source}: ${line}")
        math(EXPR bad_count "${bad_count} + 1")
      endif()
    endforeach()
  endforeach()
endforeach()

if(bad_count GREATER 0)
  message(FATAL_ERROR "include check failed: ${bad_count} bad include(s)")
endif()
message(STATUS "include check passed: ${file_count} file(s)")
