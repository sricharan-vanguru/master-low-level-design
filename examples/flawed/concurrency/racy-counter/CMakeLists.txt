find_package(Threads REQUIRED)
add_executable(flawed_racy_counter racy_counter.cpp)
target_link_libraries(flawed_racy_counter PRIVATE Threads::Threads)
