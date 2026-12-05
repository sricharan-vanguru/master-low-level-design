#include "game.hpp"

#include <algorithm>
#include <stdexcept>

namespace c4 {

Player other(Player player) { return player == Player::red ? Player::yellow : Player::red; }

Cell disc_of(Player player) { return player == Player::red ? Cell::red : Cell::yellow; }

std::string to_string(Player player) { return player == Player::red ? "Red" : "Yellow"; }

std::string to_string(Status status) {
    switch (status) {
        case Status::in_progress: return "in progress";
        case Status::red_wins: return "Red wins";
        case Status::yellow_wins: return "Yellow wins";
        case Status::draw: return "draw";
    }
    return "unknown";  // not reached: the switch covers every Status
}

std::string to_string(Refusal refusal) {
    switch (refusal) {
        case Refusal::none: return "none";
        case Refusal::game_over: return "game over";
        case Refusal::no_such_column: return "no such column";
        case Refusal::column_full: return "column full";
    }
    return "unknown";  // not reached: the switch covers every Refusal
}

// [snippet:game-constructor]
// rules_ and board_ are built in the order they are declared in the class.
// Board's constructor checks the size and throws if it is wrong; the body
// then checks the line length against that board.
Game::Game(Rules rules) : rules_(rules), board_(rules.columns, rules.rows) {
    const int longest_fit = std::min(rules.columns, rules.rows);
    if (rules.connect < min_connect || rules.connect > longest_fit) {
        throw std::invalid_argument("connect must be from 3 to " + std::to_string(longest_fit) +
                                    ", not " + std::to_string(rules.connect));
    }
}
// [/snippet:game-constructor]

// [snippet:check-move]
// Game over is checked first: once the game has ended, no move is allowed,
// whatever the column. has_column is checked before column_full, because
// column_full may only be asked about a column that exists.
Refusal Game::check_move(int column) const {
    if (status_ != Status::in_progress) return Refusal::game_over;
    if (!board_.has_column(column)) return Refusal::no_such_column;
    if (board_.column_full(column)) return Refusal::column_full;
    return Refusal::none;
}
// [/snippet:check-move]

// [snippet:play]
MoveResult Game::play(int column) {
    // 1. Validate before changing anything. A refused move returns here, so
    //    the board, the turn, and the status are exactly as they were.
    const Refusal refusal = check_move(column);
    if (refusal == Refusal::game_over) return {refusal, "The game is over."};
    if (refusal == Refusal::no_such_column) {
        return {refusal, "There is no column " + std::to_string(column) + ". Choose 0 to " +
                             std::to_string(board_.columns() - 1) + "."};
    }
    if (refusal == Refusal::column_full) {
        return {refusal, "Column " + std::to_string(column) + " is full."};
    }

    // 2. The move is allowed: place the disc, and record the move so that
    //    undo can take it back.
    const Player mover = to_move_;
    const int row = board_.drop(column, disc_of(mover));
    history_.push_back({mover, column});
    std::string message = to_string(mover) + " drops into column " + std::to_string(column) + ".";

    // 3. Decide the new status. Only the disc just placed can have made a
    //    new line, so we look from it alone. A win is checked before a draw:
    //    filling the last cell with a winning disc is a win.
    if (board_.longest_line_through(column, row) >= rules_.connect) {
        status_ = mover == Player::red ? Status::red_wins : Status::yellow_wins;
        message += " " + to_string(mover) + " wins.";
    } else if (board_.full()) {
        status_ = Status::draw;
        message += " The board is full: a draw.";
    }

    // 4. Pass the turn. After the game ends this no longer matters, because
    //    check_move refuses every move.
    to_move_ = other(mover);
    return {Refusal::none, message};
}
// [/snippet:play]

// [snippet:undo]
// This is the Command idea kept as small as it can be: a record of each
// move, and a way to reverse it. Every move is the same kind of action,
// "drop a disc into a column", and its reverse is always "take the top disc
// off that column". So one plain struct and one function are enough. Command
// objects with their own execute and undo functions would pay off only if
// there were many kinds of action, each reversed in its own way.
bool Game::undo() {
    if (history_.empty()) return false;
    const Move last = history_.back();
    history_.pop_back();
    board_.lift(last.column);
    to_move_ = last.player;  // the player who made that move moves again
    // Moves are only accepted while the game is in progress, so the game was
    // in progress just before `last`, whatever `last` did to it.
    status_ = Status::in_progress;
    return true;
}
// [/snippet:undo]

// [snippet:would-win]
// Tries the move on a copy of the board, so the real board is not touched
// and this function can be const. A board is a few small vectors, so the
// copy is cheap.
bool Game::would_win(int column, Player player) const {
    if (!board_.has_column(column) || board_.column_full(column)) return false;
    Board trial = board_;
    const int row = trial.drop(column, disc_of(player));
    return trial.longest_line_through(column, row) >= rules_.connect;
}
// [/snippet:would-win]

}  // namespace c4
