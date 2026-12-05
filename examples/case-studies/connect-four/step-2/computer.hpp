// CS-15 Connect Four, step 2: a computer opponent.
//
// The computer is a plain function, not a class behind an interface. It has
// one rule, keeps nothing between moves, and nothing yet needs to choose
// between several kinds of player while the program runs. If that changed
// (say, a human, an easy computer and a hard computer chosen from a menu), a
// small interface with one choose_column function would be the next step,
// and this function would become one implementation of it.
#pragma once

#include <optional>
#include <vector>

#include "game.hpp"

namespace c4 {

// [snippet:computer]
// Picks a column for the player whose turn it is, by a fixed rule:
//   1. if a move wins now, play it;
//   2. else, if the opponent could win next move in some column, block it
//      by playing there;
//   3. else, play the playable column nearest the centre.
// In every step, columns are tried in centre_first order, so the answer is
// always the same for the same position: no randomness, no seed.
// Returns std::nullopt if the game is over, since there is no move to make.
//
// The rule looks only one move ahead. It cannot see a double threat coming
// (two cells that each win, when it can block only one), and it does not
// notice that its own move may let the opponent win in the cell just above.
[[nodiscard]] std::optional<int> choose_column(const Game& game);

// Every column of a board `columns` wide, nearest the centre first. When
// two columns are equally near (an even width), the left one comes first.
// For 7 columns: 3 2 4 1 5 0 6. For 6 columns: 2 3 1 4 0 5.
[[nodiscard]] std::vector<int> centre_first(int columns);
// [/snippet:computer]

}  // namespace c4
