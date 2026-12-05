// Step 2 tests: the step 1 tests on the classic board, then the three
// changes (AC-5 to AC-7). Each test is named after the acceptance criterion on the
// CS-15 page that it checks:
//   AC-1  moves: red first, turns alternate, a disc falls to the lowest free cell
//   AC-2  a bad move is refused with a reason and changes nothing
//   AC-3  four in a line wins, in every direction, wherever the last disc is
//   AC-4  a full board with no line is a draw
//   AC-5  the board size and line length are chosen, within limits
//   AC-6  undo takes back the last move, even a winning one
//   AC-7  the computer wins if it can, else blocks, else plays near the centre

#include <cstddef>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "board.hpp"
#include "computer.hpp"
#include "game.hpp"
#include "lld_test.hpp"

using namespace c4;

// LLD_CHECK_EQ prints both sides when a check fails, so it needs to know how
// to print these enums.
namespace c4 {
std::ostream& operator<<(std::ostream& out, Status status) { return out << to_string(status); }
std::ostream& operator<<(std::ostream& out, Refusal refusal) { return out << to_string(refusal); }
std::ostream& operator<<(std::ostream& out, Player player) { return out << to_string(player); }
std::ostream& operator<<(std::ostream& out, Cell cell) { return out << static_cast<int>(cell); }
}  // namespace c4

namespace {

// Plays each column in `columns` ("0101" plays 0, 1, 0, 1), checking that
// every move is accepted.
void play_all(Game& game, const std::string& columns) {
    for (const char digit : columns) {
        const MoveResult result = game.play(digit - '0');  // '3' - '0' is 3
        LLD_CHECK(result.accepted());
    }
}

// Builds a board from a picture drawn top row first, as to_text prints it
// (without the spaces): 'R' red, 'Y' yellow, '.' empty. Discs are dropped
// bottom row first, so each lands where it is drawn; a disc drawn above a gap
// would fall, and the check below reports the bad picture.
Board board_from(const std::vector<std::string>& picture) {
    Board board{7, 6};
    const int height = static_cast<int>(picture.size());
    for (int row = 0; row < height; ++row) {
        // The bottom row (row 0) is the last string of the picture.
        const std::string& line = picture[static_cast<std::size_t>(height - 1 - row)];
        for (int column = 0; column < static_cast<int>(line.size()); ++column) {
            const char mark = line[static_cast<std::size_t>(column)];
            if (mark == '.') continue;
            const int landed = board.drop(column, mark == 'R' ? Cell::red : Cell::yellow);
            LLD_CHECK_EQ(landed, row);
        }
    }
    return board;
}

}  // namespace

// ---------------------------------------------------------------- AC-1

LLD_TEST(ac_1_1_red_moves_first_and_turns_alternate) {
    Game game{classic};
    LLD_CHECK_EQ(game.to_move(), Player::red);
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    LLD_CHECK(game.play(3).accepted());
    LLD_CHECK_EQ(game.to_move(), Player::yellow);
    LLD_CHECK(game.play(3).accepted());
    LLD_CHECK_EQ(game.to_move(), Player::red);
}

LLD_TEST(ac_1_2_a_disc_falls_to_the_lowest_free_cell) {
    Game game{classic};
    play_all(game, "334");
    LLD_CHECK_EQ(game.board().at(3, 0), Cell::red);
    LLD_CHECK_EQ(game.board().at(3, 1), Cell::yellow);
    LLD_CHECK_EQ(game.board().at(3, 2), Cell::empty);
    LLD_CHECK_EQ(game.board().at(4, 0), Cell::red);
    LLD_CHECK_EQ(game.board().at(0, 0), Cell::empty);
}

LLD_TEST(ac_1_3_a_move_reports_what_happened) {
    Game game{classic};
    const MoveResult result = game.play(2);
    LLD_CHECK_EQ(result.refusal, Refusal::none);
    LLD_CHECK_EQ(result.message, std::string("Red drops into column 2."));
}

LLD_TEST(ac_1_4_the_board_prints_top_row_first) {
    Game game{classic};
    play_all(game, "06");
    const std::string expected =
        ". . . . . . .\n"
        ". . . . . . .\n"
        ". . . . . . .\n"
        ". . . . . . .\n"
        ". . . . . . .\n"
        "R . . . . . Y\n"
        "0 1 2 3 4 5 6\n";
    LLD_CHECK_EQ(to_text(game.board()), expected);
}

// ---------------------------------------------------------------- AC-2

LLD_TEST(ac_2_1_a_column_off_the_board_is_refused) {
    Game game{classic};
    for (const int column : {-1, 7, 100}) {
        LLD_CHECK_EQ(game.check_move(column), Refusal::no_such_column);
        const MoveResult result = game.play(column);
        LLD_CHECK_EQ(result.refusal, Refusal::no_such_column);
        LLD_CHECK(!result.accepted());
    }
    LLD_CHECK_EQ(game.play(7).message, std::string("There is no column 7. Choose 0 to 6."));
    // Nothing changed: still red's turn on an empty board.
    LLD_CHECK_EQ(game.to_move(), Player::red);
    LLD_CHECK_EQ(to_text(game.board()), to_text(Board{7, 6}));
    // The edges themselves are allowed.
    LLD_CHECK_EQ(game.check_move(0), Refusal::none);
    LLD_CHECK_EQ(game.check_move(6), Refusal::none);
}

LLD_TEST(ac_2_2_a_full_column_is_refused) {
    Game game{classic};
    play_all(game, "000000");  // six discs, alternating colours: no line
    LLD_CHECK(game.board().column_full(0));
    LLD_CHECK_EQ(game.check_move(0), Refusal::column_full);
    const std::string before = to_text(game.board());
    const MoveResult result = game.play(0);
    LLD_CHECK_EQ(result.refusal, Refusal::column_full);
    LLD_CHECK_EQ(result.message, std::string("Column 0 is full."));
    LLD_CHECK_EQ(to_text(game.board()), before);
    LLD_CHECK_EQ(game.to_move(), Player::red);  // the same player tries again
    LLD_CHECK(game.play(1).accepted());
}

LLD_TEST(ac_2_2_a_column_with_five_discs_still_takes_one_more) {
    Game game{classic};
    play_all(game, "00000");
    LLD_CHECK(!game.board().column_full(0));
    LLD_CHECK_EQ(game.check_move(0), Refusal::none);
}

LLD_TEST(ac_2_3_no_move_is_accepted_after_a_win) {
    Game game{classic};
    play_all(game, "0101010");  // red: four up column 0
    LLD_CHECK_EQ(game.status(), Status::red_wins);
    const std::string before = to_text(game.board());
    for (const int column : {1, 2, 6}) {
        const MoveResult result = game.play(column);
        LLD_CHECK_EQ(result.refusal, Refusal::game_over);
        LLD_CHECK_EQ(result.message, std::string("The game is over."));
    }
    LLD_CHECK_EQ(to_text(game.board()), before);
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}

LLD_TEST(ac_2_3_game_over_is_the_first_reason_given) {
    Game game{classic};
    play_all(game, "0101010");
    // Off the board and a full column would also be refused, but the game
    // being over is the reason reported.
    LLD_CHECK_EQ(game.check_move(9), Refusal::game_over);
    LLD_CHECK_EQ(game.check_move(-1), Refusal::game_over);
}

LLD_TEST(ac_2_3_no_move_is_accepted_after_a_draw) {
    Game game{classic};
    play_all(game, "416210144241363310466123232265505465550030");
    LLD_CHECK_EQ(game.status(), Status::draw);
    LLD_CHECK_EQ(game.play(0).refusal, Refusal::game_over);
}

LLD_TEST(ac_2_4_the_board_throws_if_a_caller_skips_the_check) {
    Board board{7, 6};
    LLD_CHECK_THROWS(board.drop(7, Cell::red), std::out_of_range);
    LLD_CHECK_THROWS(board.drop(-1, Cell::red), std::out_of_range);
    LLD_CHECK_THROWS(board.drop(0, Cell::empty), std::logic_error);
    for (int i = 0; i < board.rows(); ++i) board.drop(0, i % 2 == 0 ? Cell::red : Cell::yellow);
    LLD_CHECK_THROWS(board.drop(0, Cell::red), std::logic_error);
    LLD_CHECK_THROWS(static_cast<void>(board.at(0, 6)), std::out_of_range);
    LLD_CHECK_THROWS(static_cast<void>(board.at(7, 0)), std::out_of_range);
}

// ---------------------------------------------------------------- AC-3
// Game-level wins: real sequences of alternating moves.

LLD_TEST(ac_3_1_four_up_a_column_wins) {
    Game game{classic};
    play_all(game, "010101");
    LLD_CHECK_EQ(game.status(), Status::in_progress);  // three is not enough
    const MoveResult result = game.play(0);
    LLD_CHECK_EQ(game.status(), Status::red_wins);
    LLD_CHECK_EQ(result.message, std::string("Red drops into column 0. Red wins."));
}

LLD_TEST(ac_3_2_four_across_wins_for_yellow_too) {
    Game game{classic};
    play_all(game, "6061526");
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "3");  // yellow: row 0, columns 0 to 3
    LLD_CHECK_EQ(game.status(), Status::yellow_wins);
}

LLD_TEST(ac_3_3_a_rising_diagonal_wins) {
    Game game{classic};
    play_all(game, "0112322336");
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "3");  // red: (0,0) (1,1) (2,2) (3,3)
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}

LLD_TEST(ac_3_4_a_falling_diagonal_wins) {
    Game game{classic};
    play_all(game, "6554344330");  // the mirror image of the test above
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "3");  // red: (3,3) (4,2) (5,1) (6,0)
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}

LLD_TEST(ac_3_5_a_disc_in_the_middle_of_a_line_completes_it) {
    Game game{classic};
    play_all(game, "001133");  // red has 0, 1 and 3 on the bottom row
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "2");  // the gap is filled: R R R R
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}

LLD_TEST(ac_3_6_a_line_ending_at_the_right_edge_wins) {
    Game game{classic};
    play_all(game, "334455");
    play_all(game, "6");
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}

// Board-level wins: positions drawn directly, so any shape can be tried.
// The second argument of longest_line_through is the row, from the bottom.

LLD_TEST(ac_3_5_lines_are_counted_both_ways_from_the_disc) {
    const Board board = board_from({
        "RRRR...",
    });
    // Whichever disc of the line is asked about, the whole line is found.
    for (int column = 0; column < 4; ++column) {
        LLD_CHECK_EQ(board.longest_line_through(column, 0), 4);
    }
    const Board diagonal = board_from({
        "...R...",
        "..RY...",
        ".RYY...",
        "RYYY...",
    });
    LLD_CHECK_EQ(diagonal.longest_line_through(0, 0), 4);  // from the low end
    LLD_CHECK_EQ(diagonal.longest_line_through(1, 1), 4);  // from the middle
    LLD_CHECK_EQ(diagonal.longest_line_through(2, 2), 4);
    LLD_CHECK_EQ(diagonal.longest_line_through(3, 3), 4);  // from the high end
}

LLD_TEST(ac_3_6_lines_at_the_edges_and_corners_count) {
    const Board left_and_top = board_from({
        "Y.....R",
        "RY....R",
        "YRY...R",
        "RYRY..R",
        "YRYR..Y",
        "RYRY..Y",
    });
    // Falling diagonal from the top-left corner (0,5) to (3,2).
    LLD_CHECK_EQ(left_and_top.longest_line_through(0, 5), 4);
    LLD_CHECK_EQ(left_and_top.longest_line_through(3, 2), 4);
    // Four up the right edge, reaching the top row.
    LLD_CHECK_EQ(left_and_top.longest_line_through(6, 5), 4);
    LLD_CHECK_EQ(left_and_top.longest_line_through(6, 2), 4);

    const Board corners = board_from({
        "......R",
        ".....RY",
        "....RYY",
        "R..RYYY",
        "R..YRRR",
        "R..RRRR",
    });
    // Across the bottom row to the bottom-right corner (6,0).
    LLD_CHECK_EQ(corners.longest_line_through(6, 0), 4);
    // Rising diagonal ending in the top-right corner (6,5).
    LLD_CHECK_EQ(corners.longest_line_through(6, 5), 4);
    // Three up the left edge only.
    LLD_CHECK_EQ(corners.longest_line_through(0, 2), 3);
}

LLD_TEST(ac_3_7_three_in_a_line_is_not_a_win) {
    // Three red in each of the four directions. The disc asked about is
    // the lowest one of each line, and for the line across, both ends.
    const Board across = board_from({"RRR...."});
    const Board up = board_from({"R......", "R......", "R......"});
    const Board rising = board_from({"..R....", ".RY....", "RYY...."});
    const Board falling = board_from({"R......", "YR.....", "YYR...."});
    LLD_CHECK_EQ(across.longest_line_through(0, 0), 3);
    LLD_CHECK_EQ(across.longest_line_through(2, 0), 3);
    LLD_CHECK_EQ(up.longest_line_through(0, 0), 3);
    LLD_CHECK_EQ(rising.longest_line_through(0, 0), 3);
    LLD_CHECK_EQ(falling.longest_line_through(2, 0), 3);
}

LLD_TEST(ac_3_7_a_gap_or_the_other_colour_breaks_a_line) {
    const Board board = board_from({
        "RR.RRYR",
    });
    LLD_CHECK_EQ(board.longest_line_through(0, 0), 2);  // the gap at 2
    LLD_CHECK_EQ(board.longest_line_through(3, 0), 2);  // R R then the gap
    LLD_CHECK_EQ(board.longest_line_through(6, 0), 1);  // Y at 5 breaks it
}

LLD_TEST(ac_3_7_a_line_does_not_wrap_past_an_edge) {
    // Three red at the right end of row 0 and one at the left end of row 1
    // would be four in a row if the board were stored as one long line that
    // wrapped around.
    const Board board = board_from({
        "R......",
        "Y...RRR",
    });
    LLD_CHECK_EQ(board.longest_line_through(6, 0), 3);
    LLD_CHECK_EQ(board.longest_line_through(0, 1), 1);
}

LLD_TEST(ac_3_7_three_and_a_blocked_end_in_a_game_is_not_a_win) {
    Game game{classic};
    play_all(game, "00112");  // red: 0, 1, 2 across; yellow on top of 0 and 1
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "3");  // yellow blocks at 3
    LLD_CHECK_EQ(game.status(), Status::in_progress);
}

LLD_TEST(ac_3_8_a_line_longer_than_four_wins) {
    const Board board = board_from({
        "RRR.RRR",
    });
    LLD_CHECK_EQ(board.longest_line_through(0, 0), 3);
    Game game{classic};
    play_all(game, "001122445566");  // red on row 0, yellow on row 1, both
    // at columns 0, 1, 2, 4, 5 and 6, with a gap at 3. Red to move.
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    LLD_CHECK_EQ(game.to_move(), Player::red);
    play_all(game, "3");  // fills the gap: seven red in a row
    LLD_CHECK_EQ(game.board().longest_line_through(3, 0), 7);
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}

LLD_TEST(ac_3_8_an_empty_cell_has_no_line) {
    const Board board{7, 6};
    LLD_CHECK_EQ(board.longest_line_through(3, 0), 0);
}

// ---------------------------------------------------------------- AC-4

LLD_TEST(ac_4_1_a_full_board_with_no_line_is_a_draw) {
    Game game{classic};
    const std::string moves = "416210144241363310466123232265505465550030";
    // Every move but the last leaves the game in progress.
    for (std::size_t i = 0; i + 1 < moves.size(); ++i) {
        LLD_CHECK(game.play(moves[i] - '0').accepted());
        LLD_CHECK_EQ(game.status(), Status::in_progress);
    }
    const MoveResult last = game.play(moves.back() - '0');
    LLD_CHECK(game.board().full());
    LLD_CHECK_EQ(game.status(), Status::draw);
    LLD_CHECK_EQ(last.message, std::string("Yellow drops into column 0. The board is full: a draw."));
}

LLD_TEST(ac_4_2_a_win_on_the_last_cell_is_a_win_not_a_draw) {
    Game game{classic};
    play_all(game, "41621014424136331046612323226550546555000");
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "3");
    LLD_CHECK(game.board().full());
    LLD_CHECK_EQ(game.status(), Status::yellow_wins);
}

// ---------------------------------------------------------------- AC-5

LLD_TEST(ac_5_1_sizes_within_the_limits_are_accepted) {
    for (const Rules rules : {Rules{4, 4, 3}, Rules{4, 4, 4}, Rules{10, 10, 10}, Rules{4, 10, 4},
                              Rules{10, 4, 4}, Rules{9, 5, 5}}) {
        const Game game{rules};
        LLD_CHECK_EQ(game.board().columns(), rules.columns);
        LLD_CHECK_EQ(game.board().rows(), rules.rows);
        LLD_CHECK_EQ(game.rules().connect, rules.connect);
        LLD_CHECK_EQ(game.status(), Status::in_progress);
    }
}

// [snippet:rules-tests]
LLD_TEST(ac_5_2_a_size_outside_the_limits_is_refused) {
    LLD_CHECK_THROWS(Game(Rules{3, 6, 3}), std::invalid_argument);
    LLD_CHECK_THROWS(Game(Rules{11, 6, 4}), std::invalid_argument);
    LLD_CHECK_THROWS(Game(Rules{7, 3, 3}), std::invalid_argument);
    LLD_CHECK_THROWS(Game(Rules{7, 11, 4}), std::invalid_argument);
    LLD_CHECK_THROWS(Game(Rules{0, 0, 0}), std::invalid_argument);
    LLD_CHECK_THROWS(Game(Rules{-7, 6, 4}), std::invalid_argument);
    LLD_CHECK_THROWS(Board(4, 3), std::invalid_argument);
    LLD_CHECK_THROWS(Board(3, 4), std::invalid_argument);
}

LLD_TEST(ac_5_3_the_line_length_must_be_at_least_three_and_fit_the_board) {
    LLD_CHECK_THROWS(Game(Rules{7, 6, 2}), std::invalid_argument);
    LLD_CHECK_THROWS(Game(Rules{7, 6, 0}), std::invalid_argument);
    LLD_CHECK_THROWS(Game(Rules{7, 6, 7}), std::invalid_argument);  // taller than 6 rows
    LLD_CHECK_THROWS(Game(Rules{5, 8, 6}), std::invalid_argument);  // wider than 5 columns
    const Game longest{Rules{7, 6, 6}};  // as long as the shorter side: allowed
    LLD_CHECK_EQ(longest.rules().connect, 6);
}
// [/snippet:rules-tests]

LLD_TEST(ac_5_4_columns_are_checked_against_the_chosen_width) {
    Game wide{Rules{9, 5, 4}};
    LLD_CHECK_EQ(wide.check_move(8), Refusal::none);
    LLD_CHECK_EQ(wide.check_move(9), Refusal::no_such_column);
    LLD_CHECK_EQ(wide.play(9).message, std::string("There is no column 9. Choose 0 to 8."));
    Game narrow{Rules{4, 5, 4}};
    LLD_CHECK_EQ(narrow.check_move(4), Refusal::no_such_column);
    LLD_CHECK_EQ(narrow.play(5).message, std::string("There is no column 5. Choose 0 to 3."));
}

LLD_TEST(ac_5_5_a_column_is_full_at_the_chosen_height) {
    Game game{Rules{5, 4, 4}};
    play_all(game, "0000");
    LLD_CHECK(game.board().column_full(0));
    LLD_CHECK_EQ(game.play(0).refusal, Refusal::column_full);
}

LLD_TEST(ac_5_6_the_chosen_line_length_decides_a_win) {
    Game three{Rules{5, 4, 3}};
    play_all(three, "0101");
    LLD_CHECK_EQ(three.status(), Status::in_progress);  // two in a line
    play_all(three, "0");
    LLD_CHECK_EQ(three.status(), Status::red_wins);  // three is enough here

    Game five{Rules{8, 7, 5}};
    play_all(five, "01010101");
    LLD_CHECK_EQ(five.status(), Status::in_progress);  // four is not enough here
    play_all(five, "0");
    LLD_CHECK_EQ(five.status(), Status::red_wins);
}

LLD_TEST(ac_5_7_a_small_board_can_end_in_a_draw) {
    Game game{Rules{4, 4, 4}};
    play_all(game, "200123231001331");
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "2");
    LLD_CHECK(game.board().full());
    LLD_CHECK_EQ(game.status(), Status::draw);
}

LLD_TEST(ac_5_8_a_small_board_prints_at_its_size) {
    Game game{Rules{4, 4, 3}};
    play_all(game, "03");
    const std::string expected =
        ". . . .\n"
        ". . . .\n"
        ". . . .\n"
        "R . . Y\n"
        "0 1 2 3\n";
    LLD_CHECK_EQ(to_text(game.board()), expected);
}

// ---------------------------------------------------------------- AC-6

// [snippet:undo-tests]
LLD_TEST(ac_6_1_undo_with_no_moves_does_nothing) {
    Game game{classic};
    LLD_CHECK(!game.undo());
    LLD_CHECK_EQ(game.to_move(), Player::red);
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    LLD_CHECK(game.history().empty());
}

LLD_TEST(ac_6_2_undo_takes_off_the_last_disc_and_gives_the_turn_back) {
    Game game{classic};
    play_all(game, "33");
    LLD_CHECK(game.undo());
    LLD_CHECK_EQ(game.board().at(3, 1), Cell::empty);   // yellow's disc is gone
    LLD_CHECK_EQ(game.board().at(3, 0), Cell::red);     // red's is still there
    LLD_CHECK_EQ(game.to_move(), Player::yellow);       // yellow moves again
    LLD_CHECK_EQ(game.history().size(), std::size_t{1});
}

LLD_TEST(ac_6_3_undo_after_a_win_reopens_the_game) {
    Game game{classic};
    play_all(game, "0101010");
    LLD_CHECK_EQ(game.status(), Status::red_wins);
    LLD_CHECK(game.undo());
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    LLD_CHECK_EQ(game.to_move(), Player::red);
    LLD_CHECK_EQ(game.board().at(0, 3), Cell::empty);
    LLD_CHECK_EQ(game.board().longest_line_through(0, 2), 3);
    // Moves are accepted again: red plays elsewhere, and yellow then makes
    // four up column 1.
    LLD_CHECK(game.play(6).accepted());
    LLD_CHECK(game.play(1).accepted());  // yellow: four up column 1
    LLD_CHECK_EQ(game.status(), Status::yellow_wins);
}

LLD_TEST(ac_6_3_undo_after_a_draw_reopens_the_game) {
    Game game{classic};
    play_all(game, "416210144241363310466123232265505465550030");
    LLD_CHECK_EQ(game.status(), Status::draw);
    LLD_CHECK(game.undo());
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    LLD_CHECK(!game.board().full());
    LLD_CHECK_EQ(game.to_move(), Player::yellow);
    LLD_CHECK_EQ(game.check_move(0), Refusal::none);  // the last cell is free again
    LLD_CHECK_EQ(game.check_move(1), Refusal::column_full);
}

LLD_TEST(ac_6_4_undoing_every_move_returns_to_the_start) {
    Game game{classic};
    const std::string moves = "3324455610";
    play_all(game, moves);
    for (std::size_t i = 0; i < moves.size(); ++i) LLD_CHECK(game.undo());
    LLD_CHECK(!game.undo());
    LLD_CHECK_EQ(to_text(game.board()), to_text(Board{7, 6}));
    LLD_CHECK_EQ(game.to_move(), Player::red);
    LLD_CHECK(game.history().empty());
}

LLD_TEST(ac_6_5_the_history_records_each_accepted_move_in_order) {
    Game game{classic};
    play_all(game, "36");
    static_cast<void>(game.play(9));  // refused: not recorded
    play_all(game, "000000");         // fills column 0
    static_cast<void>(game.play(0));  // refused: full, not recorded
    LLD_CHECK_EQ(game.history().size(), std::size_t{8});
    LLD_CHECK_EQ(game.history()[0].column, 3);
    LLD_CHECK_EQ(game.history()[0].player, Player::red);
    LLD_CHECK_EQ(game.history()[1].column, 6);
    LLD_CHECK_EQ(game.history()[1].player, Player::yellow);
    LLD_CHECK_EQ(game.history().back().column, 0);
    LLD_CHECK_EQ(game.history().back().player, Player::yellow);
}

LLD_TEST(ac_6_6_after_undo_a_different_move_can_be_played) {
    Game game{classic};
    play_all(game, "33");
    LLD_CHECK(game.undo());
    play_all(game, "4");  // yellow plays 4 instead of 3
    LLD_CHECK_EQ(game.board().at(4, 0), Cell::yellow);
    LLD_CHECK_EQ(game.board().at(3, 1), Cell::empty);
    LLD_CHECK_EQ(game.history().back().column, 4);
    LLD_CHECK_EQ(game.to_move(), Player::red);
}

LLD_TEST(ac_6_7_the_board_refuses_to_lift_from_an_empty_column) {
    Board board{7, 6};
    LLD_CHECK_THROWS(board.lift(0), std::logic_error);
    LLD_CHECK_THROWS(board.lift(7), std::out_of_range);
    board.drop(2, Cell::red);
    board.lift(2);
    LLD_CHECK(board.column_empty(2));
}
// [/snippet:undo-tests]

// ---------------------------------------------------------------- AC-7

LLD_TEST(ac_7_1_columns_are_tried_from_the_centre_out) {
    LLD_CHECK(centre_first(7) == (std::vector<int>{3, 2, 4, 1, 5, 0, 6}));
    LLD_CHECK(centre_first(6) == (std::vector<int>{2, 3, 1, 4, 0, 5}));
    LLD_CHECK(centre_first(4) == (std::vector<int>{1, 2, 0, 3}));
    LLD_CHECK(centre_first(5) == (std::vector<int>{2, 1, 3, 0, 4}));
}

LLD_TEST(ac_7_1_with_nothing_to_win_or_block_the_centre_is_chosen) {
    const Game empty{classic};
    LLD_CHECK(choose_column(empty) == std::optional<int>{3});
    const Game even{Rules{6, 6, 4}};
    LLD_CHECK(choose_column(even) == std::optional<int>{2});  // left of the two centres
}

LLD_TEST(ac_7_1_a_full_centre_column_is_skipped) {
    Game game{classic};
    play_all(game, "333333");  // column 3 full, alternating, no line
    LLD_CHECK(choose_column(game) == std::optional<int>{2});
    play_all(game, "222222");  // and column 2
    LLD_CHECK(choose_column(game) == std::optional<int>{4});
}

LLD_TEST(ac_7_2_a_winning_move_is_played) {
    Game game{classic};
    play_all(game, "6061526");  // yellow can win at 3 on the bottom row
    LLD_CHECK_EQ(game.to_move(), Player::yellow);
    LLD_CHECK(choose_column(game) == std::optional<int>{3});
}

// [snippet:computer-tests]
LLD_TEST(ac_7_2_winning_comes_before_blocking) {
    Game game{classic};
    // Red has three up column 0, yellow three up column 1. Red to move:
    // blocking column 1 would be wrong, because column 0 wins at once.
    play_all(game, "010101");
    LLD_CHECK(choose_column(game) == std::optional<int>{0});
    play_all(game, "0");
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}

LLD_TEST(ac_7_2_the_computer_wins_far_from_the_centre) {
    Game game{classic};
    play_all(game, "101020");  // yellow: three up column 0
    play_all(game, "6");       // red does not block, so yellow can win at 0
    LLD_CHECK_EQ(game.to_move(), Player::yellow);
    LLD_CHECK(choose_column(game) == std::optional<int>{0});
}

LLD_TEST(ac_7_3_a_threat_up_a_column_is_blocked) {
    Game game{classic};
    play_all(game, "06061");  // yellow: two up column 6
    play_all(game, "6");      // yellow: three up column 6
    // Red to move, cannot win, yellow wins next at 6 unless red plays there.
    LLD_CHECK_EQ(game.to_move(), Player::red);
    LLD_CHECK(choose_column(game) == std::optional<int>{6});
}

LLD_TEST(ac_7_3_a_threat_across_is_blocked_at_the_end_nearer_the_centre) {
    Game game{classic};
    play_all(game, "511223");  // yellow: row 0 at 1, 2, 3; both ends open
    LLD_CHECK_EQ(game.to_move(), Player::red);
    // Yellow would win at 0 or at 4. The computer blocks 4, nearer the centre.
    LLD_CHECK(choose_column(game) == std::optional<int>{4});
    // The rule sees one threat at a time: yellow still wins at 0.
    play_all(game, "40");
    LLD_CHECK_EQ(game.status(), Status::yellow_wins);
}
// [/snippet:computer-tests]

LLD_TEST(ac_7_3_the_computer_blocks_as_yellow_too) {
    Game game{classic};
    play_all(game, "16263");  // red: row 0 at 1, 2, 3; yellow: two up column 6
    LLD_CHECK_EQ(game.to_move(), Player::yellow);
    // Red would win at 0 or 4; yellow blocks 4, nearer the centre.
    LLD_CHECK(choose_column(game) == std::optional<int>{4});
}

LLD_TEST(ac_7_4_there_is_no_move_when_the_game_is_over) {
    Game game{classic};
    play_all(game, "0101010");
    LLD_CHECK(choose_column(game) == std::nullopt);
    Game drawn{classic};
    play_all(drawn, "416210144241363310466123232265505465550030");
    LLD_CHECK(choose_column(drawn) == std::nullopt);
}

LLD_TEST(ac_7_4_the_choice_is_always_the_same_and_changes_nothing) {
    Game game{classic};
    play_all(game, "33421");
    const std::string before = to_text(game.board());
    const std::optional<int> first = choose_column(game);
    LLD_CHECK(first.has_value());
    for (int i = 0; i < 5; ++i) LLD_CHECK(choose_column(game) == first);
    LLD_CHECK_EQ(to_text(game.board()), before);
    LLD_CHECK_EQ(game.history().size(), std::size_t{5});
}

LLD_TEST(ac_7_4_the_computer_always_chooses_a_legal_move) {
    // The computer plays both sides until the game ends. Every choice must
    // be accepted, and the game must end within a full board of moves.
    for (const Rules rules : {classic, Rules{4, 4, 3}, Rules{10, 4, 4}, Rules{5, 9, 5}}) {
        Game game{rules};
        int moves = 0;
        while (game.status() == Status::in_progress) {
            const std::optional<int> column = choose_column(game);
            LLD_CHECK(column.has_value());
            if (!column) break;
            LLD_CHECK(game.play(*column).accepted());
            ++moves;
            if (moves > rules.columns * rules.rows) break;  // would mean a bug
        }
        LLD_CHECK(game.status() != Status::in_progress);
        LLD_CHECK(moves <= rules.columns * rules.rows);
    }
}

LLD_TEST(ac_7_5_would_win_ignores_the_turn_and_changes_nothing) {
    Game game{classic};
    play_all(game, "0101");  // red two up column 0, yellow two up column 1
    play_all(game, "0");     // red: three up column 0; yellow to move
    LLD_CHECK(game.would_win(0, Player::red));      // not red's turn, still true
    LLD_CHECK(!game.would_win(0, Player::yellow));
    LLD_CHECK(!game.would_win(1, Player::yellow));  // yellow has only two
    LLD_CHECK(!game.would_win(7, Player::red));     // no such column
    LLD_CHECK(!game.would_win(-1, Player::red));
    LLD_CHECK_EQ(game.board().at(0, 3), Cell::empty);
    LLD_CHECK_EQ(game.history().size(), std::size_t{5});
}

LLD_TEST(ac_7_5_would_win_is_false_for_a_full_column) {
    Game game{Rules{4, 4, 3}};
    // Column 0 full as R Y R Y; on top would be row 4, off the board.
    play_all(game, "0000");
    LLD_CHECK(!game.would_win(0, Player::red));
    LLD_CHECK(!game.would_win(0, Player::yellow));
}
