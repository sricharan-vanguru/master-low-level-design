#include "game.hpp"

namespace tic_tac_toe {

// [snippet:play]
MoveResult Game::play(Mark player, int row, int col) {
    // Check everything first, so that a refused move changes nothing.
    if (state_ != GameState::in_progress) return MoveResult::game_over;
    if (player != current_) return MoveResult::not_your_turn;
    if (!Board::in_bounds(row, col)) return MoveResult::out_of_bounds;
    if (!board_.is_empty(row, col)) return MoveResult::cell_taken;

    // The move is legal: play it, then decide what happens next. Only the
    // player who just moved can have made a line, so only they are checked.
    board_.place(row, col, player);
    if (board_.has_line(player)) {
        state_ = player == Mark::x ? GameState::x_won : GameState::o_won;
    } else if (board_.is_full()) {
        state_ = GameState::draw;  // no line and no empty cell: nobody can win
    } else {
        current_ = other(player);  // the game goes on: hand the turn over
    }
    return MoveResult::accepted;
}
// [/snippet:play]

}  // namespace tic_tac_toe
