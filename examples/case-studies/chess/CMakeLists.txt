# CS-13 Chess, built in steps. Each step is the whole program at that
# point in the study, and is built and tested on its own.
#   step-1  board and pieces as values, legal moves (castling, en passant,
#           promotion), refusals with reasons, check, mate, stalemate,
#           undo and redo from move records
#   step-2  change: chess clocks, and PGN export in standard algebraic notation
set(cs_chess_sources_1 position.cpp game.cpp)
set(cs_chess_sources_2 ${cs_chess_sources_1} chess_clock.cpp pgn.cpp)
foreach(step IN ITEMS 1 2)
  list(TRANSFORM cs_chess_sources_${step} PREPEND step-${step}/ OUTPUT_VARIABLE sources)
  add_library(cs_chess_step${step} STATIC ${sources})
  target_include_directories(cs_chess_step${step} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/step-${step})
  lld_add_test(cs_chess_step${step}_tests
    SOURCES step-${step}/tests/test_step${step}.cpp LABELS unit)
  target_link_libraries(cs_chess_step${step}_tests PRIVATE cs_chess_step${step})
  lld_add_example(cs_chess_step${step}_demo SOURCES step-${step}/main.cpp
    EXPECTED_OUTPUT step-${step}/expected_output.txt)
  target_link_libraries(cs_chess_step${step}_demo PRIVATE cs_chess_step${step})
endforeach()
