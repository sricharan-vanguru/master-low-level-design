// CS-15 Connect Four, step 2: the game rules.
//
// Game owns the board and decides everything the board does not: whose
// turn it is, whether a move is allowed, and whether the game has been won
// or drawn.
//
// Changed from step 1: the board size and the line length are chosen when
// the game is made (Rules), and every accepted move is recorded so that it
// can be undone.
#pragma once

#include <string>
#include <vector>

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

// [snippet:rules]
// The size of the board and the length of a winning line. There are no
// default values: every game states all three, and the compiler's
// missing-field warning (an error in this project's build) catches a
// forgotten one in Rules{7, 6}.
struct Rules {
    int columns;
    int rows;
    int connect;  // a line this long, or longer, wins
};

// The usual game: 7 columns, 6 rows, four in a line.
inline constexpr Rules classic{7, 6, 4};
// [/snippet:rules]

// [snippet:move]
// One accepted move, as kept in the history: who dropped a disc, and into
// which column. The row is not stored: undoing the move always takes the
// top disc off that column, wherever it is.
struct Move {
    Player player;
    int column;
};
// [/snippet:move]

// [snippet:game]
// One game of Connect Four.
class Game {
public:
    // The shortest winning line allowed.
    static constexpr int min_connect = 3;

    // Starts a game with an empty board. Throws std::invalid_argument if the
    // board size is outside Board's limits, or if connect is below
    // min_connect or longer than the board's width or height. (A longer
    // line could still fit across a wide board, but this example asks that
    // a winning line fit in every direction, up as well as across.)
    explicit Game(Rules rules);

    // Checks a move for the player whose turn it is, without changing
    // anything. Returns the first reason that applies, in this order: the
    // game is already over, the column does not exist, the column is full.
    // Returns Refusal::none if the move is allowed.
    [[nodiscard]] Refusal check_move(int column) const;

    // The player whose turn it is drops a disc into column. A refused move
    // changes nothing and the same player is still to move. An accepted move
    // places the disc, records it in the history, then the game is won,
    // drawn, or still in progress, and the turn passes to the other player.
    MoveResult play(int column);

    // Takes back the last accepted move: its disc comes off the board, it is
    // that player's turn again, and the game is in progress again, even if
    // that move had won or drawn it. Returns false, and changes nothing, if
    // no move has been made.
    [[nodiscard]] bool undo();

    // True if `player` dropping a disc into `column` now would make a
    // winning line. False if the column does not exist or is full. It does
    // not care whose turn it is, and changes nothing. The computer player
    // uses it to look one move ahead.
    [[nodiscard]] bool would_win(int column, Player player) const;

    [[nodiscard]] const Rules& rules() const { return rules_; }
    [[nodiscard]] Status status() const { return status_; }
    // Whose turn it is. Only meaningful while the game is in progress.
    [[nodiscard]] Player to_move() const { return to_move_; }
    [[nodiscard]] const Board& board() const { return board_; }
    // Every accepted move still on the board, oldest first.
    [[nodiscard]] const std::vector<Move>& history() const { return history_; }

private:
    Rules rules_;
    Board board_;
    Player to_move_ = Player::red;
    Status status_ = Status::in_progress;
    std::vector<Move> history_;
};
// [/snippet:game]

}  // namespace c4
