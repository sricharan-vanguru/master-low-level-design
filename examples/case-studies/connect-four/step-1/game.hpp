// CS-15 Connect Four, step 1: the game rules.
//
// Game owns the board and decides everything the board does not: whose
// turn it is, whether a move is allowed, and whether the game has been won
// or drawn.
#pragma once

#include <string>

#include "board.hpp"

namespace c4 {

// [snippet:player]
// The two players. Red always moves first.
enum class Player { red, yellow };

// The other player: red gives yellow, yellow gives red.
[[nodiscard]] Player other(Player player);
// The disc a player drops: Cell::red for red, Cell::yellow for yellow.
[[nodiscard]] Cell disc_of(Player player);
// "Red" or "Yellow".
[[nodiscard]] std::string to_string(Player player);
// [/snippet:player]

// [snippet:status]
// Where the game is. The winner is part of the value (red_wins or
// yellow_wins), so there is no separate "winner" field that could disagree
// with it, such as a draw that also has a winner.
enum class Status { in_progress, red_wins, yellow_wins, draw };

// "in progress", "Red wins", "Yellow wins", or "draw".
[[nodiscard]] std::string to_string(Status status);
// [/snippet:status]

// [snippet:refusal]
// Why a move was refused. none means the move is allowed.
enum class Refusal { none, game_over, no_such_column, column_full };

// "none", "game over", "no such column", or "column full".
[[nodiscard]] std::string to_string(Refusal refusal);

// What play() returns. refusal says, for a program, what happened; message
// says it in words for the person playing.
struct MoveResult {
    Refusal refusal = Refusal::none;
    std::string message;

    [[nodiscard]] bool accepted() const { return refusal == Refusal::none; }
};
// [/snippet:refusal]

// [snippet:game]
// One game of Connect Four on a 7 by 6 board; four in a line wins.
class Game {
public:
    // A line this long, or longer, wins.
    static constexpr int connect = 4;

    // Checks a move for the player whose turn it is, without changing
    // anything. Returns the first reason that applies, in this order: the
    // game is already over, the column does not exist, the column is full.
    // Returns Refusal::none if the move is allowed.
    [[nodiscard]] Refusal check_move(int column) const;

    // The player whose turn it is drops a disc into column. A refused move
    // changes nothing and the same player is still to move. An accepted move
    // places the disc, then the game is won, drawn, or still in progress,
    // and the turn passes to the other player.
    MoveResult play(int column);

    [[nodiscard]] Status status() const { return status_; }
    // Whose turn it is. Only meaningful while the game is in progress.
    [[nodiscard]] Player to_move() const { return to_move_; }
    [[nodiscard]] const Board& board() const { return board_; }

private:
    Board board_;
    Player to_move_ = Player::red;
    Status status_ = Status::in_progress;
};
// [/snippet:game]

}  // namespace c4
