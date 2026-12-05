// Step 1 tests. Each test is named after the acceptance criterion on the
// CS-15 page that it checks:
//   AC-1  moves: red first, turns alternate, a disc falls to the lowest free cell
//   AC-2  a bad move is refused with a reason and changes nothing
//   AC-3  four in a line wins, in every direction, wherever the last disc is
//   AC-4  a full board with no line is a draw

#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "board.hpp"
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

// [snippet:play-all]
// Plays each column in `columns` ("0101" plays 0, 1, 0, 1), checking that
// every move is accepted.
void play_all(Game& game, const std::string& columns) {
    for (const char digit : columns) {
        const MoveResult result = game.play(digit - '0');  // '3' - '0' is 3
        LLD_CHECK(result.accepted());
    }
}
// [/snippet:play-all]

// Builds a board from a picture drawn top row first, as to_text prints it
// (without the spaces): 'R' red, 'Y' yellow, '.' empty. Discs are dropped
// bottom row first, so each lands where it is drawn; a disc drawn above a gap
// would fall, and the check below reports the bad picture.
Board board_from(const std::vector<std::string>& picture) {
    Board board;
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
    Game game;
    LLD_CHECK_EQ(game.to_move(), Player::red);
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    LLD_CHECK(game.play(3).accepted());
    LLD_CHECK_EQ(game.to_move(), Player::yellow);
    LLD_CHECK(game.play(3).accepted());
    LLD_CHECK_EQ(game.to_move(), Player::red);
}

LLD_TEST(ac_1_2_a_disc_falls_to_the_lowest_free_cell) {
    Game game;
    play_all(game, "334");
    LLD_CHECK_EQ(game.board().at(3, 0), Cell::red);
    LLD_CHECK_EQ(game.board().at(3, 1), Cell::yellow);
    LLD_CHECK_EQ(game.board().at(3, 2), Cell::empty);
    LLD_CHECK_EQ(game.board().at(4, 0), Cell::red);
    LLD_CHECK_EQ(game.board().at(0, 0), Cell::empty);
}

LLD_TEST(ac_1_3_a_move_reports_what_happened) {
    Game game;
    const MoveResult result = game.play(2);
    LLD_CHECK_EQ(result.refusal, Refusal::none);
    LLD_CHECK_EQ(result.message, std::string("Red drops into column 2."));
}

LLD_TEST(ac_1_4_the_board_prints_top_row_first) {
    Game game;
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

// [snippet:refusal-tests]
LLD_TEST(ac_2_1_a_column_off_the_board_is_refused) {
    Game game;
    for (const int column : {-1, 7, 100}) {
        LLD_CHECK_EQ(game.check_move(column), Refusal::no_such_column);
        const MoveResult result = game.play(column);
        LLD_CHECK_EQ(result.refusal, Refusal::no_such_column);
        LLD_CHECK(!result.accepted());
    }
    LLD_CHECK_EQ(game.play(7).message, std::string("There is no column 7. Choose 0 to 6."));
    // Nothing changed: still red's turn on an empty board.
    LLD_CHECK_EQ(game.to_move(), Player::red);
    LLD_CHECK_EQ(to_text(game.board()), to_text(Board{}));
    // The edges themselves are allowed.
    LLD_CHECK_EQ(game.check_move(0), Refusal::none);
    LLD_CHECK_EQ(game.check_move(6), Refusal::none);
}

LLD_TEST(ac_2_2_a_full_column_is_refused) {
    Game game;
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
    Game game;
    play_all(game, "00000");
    LLD_CHECK(!game.board().column_full(0));
    LLD_CHECK_EQ(game.check_move(0), Refusal::none);
}

LLD_TEST(ac_2_3_no_move_is_accepted_after_a_win) {
    Game game;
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
    Game game;
    play_all(game, "0101010");
    // Off the board and a full column would also be refused, but the game
    // being over is the reason reported.
    LLD_CHECK_EQ(game.check_move(9), Refusal::game_over);
    LLD_CHECK_EQ(game.check_move(-1), Refusal::game_over);
}

LLD_TEST(ac_2_3_no_move_is_accepted_after_a_draw) {
    Game game;
    play_all(game, "416210144241363310466123232265505465550030");
    LLD_CHECK_EQ(game.status(), Status::draw);
    LLD_CHECK_EQ(game.play(0).refusal, Refusal::game_over);
}

LLD_TEST(ac_2_4_the_board_throws_if_a_caller_skips_the_check) {
    Board board;
    LLD_CHECK_THROWS(board.drop(7, Cell::red), std::out_of_range);
    LLD_CHECK_THROWS(board.drop(-1, Cell::red), std::out_of_range);
    LLD_CHECK_THROWS(board.drop(0, Cell::empty), std::logic_error);
    for (int i = 0; i < Board::rows; ++i) board.drop(0, i % 2 == 0 ? Cell::red : Cell::yellow);
    LLD_CHECK_THROWS(board.drop(0, Cell::red), std::logic_error);
    LLD_CHECK_THROWS(static_cast<void>(board.at(0, 6)), std::out_of_range);
    LLD_CHECK_THROWS(static_cast<void>(board.at(7, 0)), std::out_of_range);
}
// [/snippet:refusal-tests]

// ---------------------------------------------------------------- AC-3
// Game-level wins: real sequences of alternating moves.

LLD_TEST(ac_3_1_four_up_a_column_wins) {
    Game game;
    play_all(game, "010101");
    LLD_CHECK_EQ(game.status(), Status::in_progress);  // three is not enough
    const MoveResult result = game.play(0);
    LLD_CHECK_EQ(game.status(), Status::red_wins);
    LLD_CHECK_EQ(result.message, std::string("Red drops into column 0. Red wins."));
}

LLD_TEST(ac_3_2_four_across_wins_for_yellow_too) {
    Game game;
    play_all(game, "6061526");
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "3");  // yellow: row 0, columns 0 to 3
    LLD_CHECK_EQ(game.status(), Status::yellow_wins);
}

LLD_TEST(ac_3_3_a_rising_diagonal_wins) {
    Game game;
    play_all(game, "0112322336");
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "3");  // red: (0,0) (1,1) (2,2) (3,3)
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}

LLD_TEST(ac_3_4_a_falling_diagonal_wins) {
    Game game;
    play_all(game, "6554344330");  // the mirror image of the test above
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "3");  // red: (3,3) (4,2) (5,1) (6,0)
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}

// [snippet:middle-test]
LLD_TEST(ac_3_5_a_disc_in_the_middle_of_a_line_completes_it) {
    Game game;
    play_all(game, "001133");  // red has 0, 1 and 3 on the bottom row
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "2");  // the gap is filled: R R R R
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}
// [/snippet:middle-test]

LLD_TEST(ac_3_6_a_line_ending_at_the_right_edge_wins) {
    Game game;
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
    Game game;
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
    Game game;
    play_all(game, "001122445566");  // red on row 0, yellow on row 1, both
    // at columns 0, 1, 2, 4, 5 and 6, with a gap at 3. Red to move.
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    LLD_CHECK_EQ(game.to_move(), Player::red);
    play_all(game, "3");  // fills the gap: seven red in a row
    LLD_CHECK_EQ(game.board().longest_line_through(3, 0), 7);
    LLD_CHECK_EQ(game.status(), Status::red_wins);
}

LLD_TEST(ac_3_8_an_empty_cell_has_no_line) {
    const Board board;
    LLD_CHECK_EQ(board.longest_line_through(3, 0), 0);
}

// ---------------------------------------------------------------- AC-4

LLD_TEST(ac_4_1_a_full_board_with_no_line_is_a_draw) {
    Game game;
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
    Game game;
    play_all(game, "41621014424136331046612323226550546555000");
    LLD_CHECK_EQ(game.status(), Status::in_progress);
    play_all(game, "3");
    LLD_CHECK(game.board().full());
    LLD_CHECK_EQ(game.status(), Status::yellow_wins);
}
