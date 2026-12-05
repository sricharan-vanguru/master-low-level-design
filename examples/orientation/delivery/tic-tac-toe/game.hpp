#pragma once

#include "board.hpp"

namespace tic_tac_toe {

// [snippet:game]
// One state per situation, so impossible combinations ("over but nobody
// won and not a draw") cannot be represented.
enum class GameState { in_progress, x_won, o_won, draw };

// Why a move was refused, so the caller can tell the player.
enum class MoveResult { accepted, game_over, not_your_turn, out_of_bounds, cell_taken };

// Runs one game: whose turn it is, whether it has ended, and who won.
// Owns its Board by value.
class Game {
public:
    // Checks the move; if it is allowed, plays it and moves the game on.
    // A refused move changes nothing. The result says which, and why;
    // [[nodiscard]] asks the compiler to warn a caller who ignores it.
    [[nodiscard]] MoveResult play(Mark player, int row, int col);

    [[nodiscard]] GameState state() const { return state_; }
    // Whose turn it is. After the game ends it is not changed again, so it
    // names the player who made the last move (the winner, after a win).
    [[nodiscard]] Mark current_player() const { return current_; }
    // A read-only view of the board: `const Board&` lets a caller look at
    // the cells without copying them, and without being able to change them.
    [[nodiscard]] const Board& board() const { return board_; }

private:
    // Game has no constructor of its own: these member initialisers set up
    // a new game. board_ starts with every cell empty, X to move, and the
    // game in progress.
    Board board_;
    Mark current_ = Mark::x;  // X always starts.
    GameState state_ = GameState::in_progress;
};
// [/snippet:game]

}  // namespace tic_tac_toe
