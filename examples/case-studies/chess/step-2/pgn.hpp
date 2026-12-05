#pragma once

#include <string>

#include "game.hpp"
#include "move.hpp"
#include "position.hpp"

namespace chess {

// The values of PGN's "Seven Tag Roster" that the game itself does not
// know. "?" means unknown, as the PGN standard asks; the Result tag comes
// from the game.
struct PgnTags {
    std::string event = "?";
    std::string site = "?";
    std::string date = "????.??.??";  // YYYY.MM.DD, with ?? for unknown parts
    std::string round = "?";
    std::string white = "?";
    std::string black = "?";
};

// Standard algebraic notation for `move`, which must be legal in `before`:
// e4, Nf3, exd5, O-O, e8=Q, and a trailing + for check or # for mate.
// When two or more pieces of the same kind could legally reach the
// square, the from-square is told apart by its file (Nbd2), else its rank
// (R1a3), else both (Qa1b2). Only legal moves count, so a pinned piece
// does not cause a disambiguation.
[[nodiscard]] std::string to_san(const Position& before, const Move& move);

// "1-0", "0-1", "1/2-1/2", or "*" for a game still in progress.
[[nodiscard]] std::string result_token(GameState state);

// The game in PGN export format: the seven tags, then TimeControl for a
// timed game, SetUp and FEN when it did not begin at the standard start,
// and Termination "time forfeit" when a flag fell; a blank line; then the
// moves from the history with their numbers, and the result, in lines of
// at most 79 characters. Moves that were undone are not included.
[[nodiscard]] std::string to_pgn(const Game& game, const PgnTags& tags);

}  // namespace chess
