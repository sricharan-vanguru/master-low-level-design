// CS-15 Connect Four, step 1: the board.
//
// The board only knows where the discs are. It does not know whose turn it
// is or how long a line has to be to win: those are rules of the game, and
// they live in Game (game.hpp).
#pragma once

#include <array>
#include <string>
#include <vector>

namespace c4 {

// [snippet:cell]
// What one cell of the board holds. A cell above the top disc of its column
// is empty.
enum class Cell { empty, red, yellow };
// [/snippet:cell]

// [snippet:board]
// A board 7 columns wide and 6 rows high. Columns are numbered 0 to 6 from
// the left and rows 0 to 5 from the bottom, so (column 0, row 0) is the
// bottom-left cell.
//
// Each column is stored as a stack of the discs in it, bottom disc first.
// A disc always falls to the lowest free cell, so a column never has a gap:
// dropping a disc is a push_back, and the height of a column is the size of
// its stack.
class Board {
public:
    static constexpr int columns = 7;
    static constexpr int rows = 6;

    // True if column is one of 0 to 6.
    [[nodiscard]] bool has_column(int column) const;
    // True if the column already holds 6 discs. The column must exist.
    [[nodiscard]] bool column_full(int column) const;
    // True if every column is full, so no move is left.
    [[nodiscard]] bool full() const;
    // What is at (column, row): a disc, or Cell::empty above the top disc.
    // Throws std::out_of_range for a cell outside the board.
    [[nodiscard]] Cell at(int column, int row) const;

    // Puts disc on top of column and returns the row it landed in.
    // Throws std::out_of_range if the column does not exist, and
    // std::logic_error if the column is full or disc is Cell::empty.
    // Game checks a move before calling this, so a throw here means a bug in
    // the caller, not a bad move by a player.
    int drop(int column, Cell disc);

    // The length of the longest straight line of same-colour discs that
    // passes through (column, row), in any of the four directions
    // (across, up, and the two diagonals). 0 if that cell is empty.
    [[nodiscard]] int longest_line_through(int column, int row) const;

private:
    [[nodiscard]] bool inside(int column, int row) const;
    [[nodiscard]] int count_from(int column, int row, int column_step, int row_step) const;
    [[nodiscard]] const std::vector<Cell>& stack(int column) const;

    // stacks_[c] holds the discs in column c, bottom first. Every stack
    // starts empty.
    std::array<std::vector<Cell>, columns> stacks_;
};
// [/snippet:board]

// The board as text, top row first, for the demo and for reading test
// failures: '.' is empty, 'R' is red, 'Y' is yellow, and the last line
// numbers the columns.
[[nodiscard]] std::string to_text(const Board& board);

}  // namespace c4
