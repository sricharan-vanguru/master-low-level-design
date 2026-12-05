#include <initializer_list>
#include <stdexcept>
#include <utility>

#include "game.hpp"
#include "lld_test.hpp"

using namespace tic_tac_toe;

// namespace { ... } with no name keeps these helpers private to this file.
namespace {

// Plays (row, col) pairs, alternating X and O from X, and returns the
// game. play_all({{0, 0}, {1, 1}}) means "X at (0, 0), then O at (1, 1)".
// The parameter type, std::initializer_list<std::pair<int, int>>, is what
// lets a caller write a brace list of pairs straight into the call.
// `const auto& [row, col]` unpacks each pair into two names (a structured
// binding). play returns a MoveResult that these tests do not need, and
// play is [[nodiscard]], so static_cast<void>(...) says "ignored on
// purpose" and keeps the compiler from warning.
Game play_all(std::initializer_list<std::pair<int, int>> cells) {
    Game game;
    Mark player = Mark::x;
    for (const auto& [row, col] : cells) {
        static_cast<void>(game.play(player, row, col));
        player = other(player);
    }
    return game;
}

}  // namespace

// [snippet:tests]
// LLD_TEST(name) defines one test. LLD_CHECK(condition) records a failure
// if the condition is false, and LLD_CHECK_THROWS(expression, type) fails
// unless the expression throws that type of exception. They come from
// the site's small test header, lld_test.hpp.
LLD_TEST(x_starts_and_turns_alternate) {
    Game game;
    LLD_CHECK(game.current_player() == Mark::x);
    LLD_CHECK(game.play(Mark::x, 0, 0) == MoveResult::accepted);
    LLD_CHECK(game.current_player() == Mark::o);
}

// One game for each kind of line. Moves alternate X, O, X, O, ...
LLD_TEST(a_row_a_column_and_both_diagonals_win) {
    // X takes the top row: (0,0) (0,1) (0,2).
    LLD_CHECK(play_all({{0, 0}, {1, 0}, {0, 1}, {1, 1}, {0, 2}}).state() == GameState::x_won);
    // O takes the middle column: (0,1) (1,1) (2,1).
    LLD_CHECK(play_all({{0, 0}, {0, 1}, {1, 0}, {1, 1}, {2, 2}, {2, 1}}).state() ==
              GameState::o_won);
    // X takes the main diagonal: (0,0) (1,1) (2,2).
    LLD_CHECK(play_all({{0, 0}, {0, 1}, {1, 1}, {0, 2}, {2, 2}}).state() == GameState::x_won);
    // X takes the other diagonal: (0,2) (1,1) (2,0).
    LLD_CHECK(play_all({{0, 2}, {0, 0}, {1, 1}, {0, 1}, {2, 0}}).state() == GameState::x_won);
}

LLD_TEST(a_full_board_with_no_line_is_a_draw) {
    // X O X / X O O / O X X
    const Game game =
        play_all({{0, 0}, {0, 1}, {0, 2}, {1, 1}, {1, 0}, {1, 2}, {2, 1}, {2, 0}, {2, 2}});
    LLD_CHECK(game.state() == GameState::draw);
}

LLD_TEST(a_win_on_the_last_cell_is_a_win_not_a_draw) {
    // O X X / X O X / O O X: X's move into the last empty cell completes
    // the right-hand column, so the game is won, not drawn.
    const Game game =
        play_all({{0, 1}, {0, 0}, {0, 2}, {1, 1}, {1, 0}, {2, 0}, {1, 2}, {2, 1}, {2, 2}});
    LLD_CHECK(game.state() == GameState::x_won);
}

// Each refused move is tried after X has taken the centre; afterwards it
// is still O's turn, (0, 0) is still empty, and the game is still going.
LLD_TEST(refused_moves_change_nothing) {
    Game game;
    static_cast<void>(game.play(Mark::x, 1, 1));
    LLD_CHECK(game.play(Mark::x, 0, 0) == MoveResult::not_your_turn);
    LLD_CHECK(game.play(Mark::o, 1, 1) == MoveResult::cell_taken);
    LLD_CHECK(game.play(Mark::o, 3, 0) == MoveResult::out_of_bounds);
    LLD_CHECK(game.play(Mark::o, 0, -1) == MoveResult::out_of_bounds);
    LLD_CHECK(game.current_player() == Mark::o);
    LLD_CHECK(game.board().is_empty(0, 0));
    LLD_CHECK(game.state() == GameState::in_progress);
}

LLD_TEST(no_move_is_accepted_after_the_game_ends) {
    Game game = play_all({{0, 0}, {1, 0}, {0, 1}, {1, 1}, {0, 2}});
    LLD_CHECK(game.play(Mark::o, 2, 2) == MoveResult::game_over);
    LLD_CHECK(game.board().is_empty(2, 2));
}

// The Board on its own: misuse is a programming error, so it throws.
// mark_at is [[nodiscard]], so its unused result is cast to void, as in
// play_all, before LLD_CHECK_THROWS evaluates it.
LLD_TEST(the_board_rejects_a_taken_or_outside_cell) {
    Board board;
    board.place(0, 0, Mark::x);
    LLD_CHECK_THROWS(board.place(0, 0, Mark::o), std::logic_error);
    LLD_CHECK_THROWS(board.place(3, 0, Mark::o), std::logic_error);
    LLD_CHECK_THROWS(static_cast<void>(board.mark_at(-1, 0)), std::out_of_range);
}
// [/snippet:tests]
