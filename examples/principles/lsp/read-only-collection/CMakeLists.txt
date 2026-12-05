add_library(principles_songs_lib STATIC song.cpp before.cpp song_list.cpp playlist.cpp chart.cpp)
target_include_directories(principles_songs_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

lld_add_example(principles_songs SOURCES main.cpp EXPECTED_OUTPUT expected_output.txt)
target_link_libraries(principles_songs PRIVATE principles_songs_lib)

lld_add_test(principles_songs_tests SOURCES test_song_lists.cpp)
target_link_libraries(principles_songs_tests PRIVATE principles_songs_lib)
