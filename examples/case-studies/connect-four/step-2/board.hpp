// CS-15 Connect Four, step 2: the board, now of any size within limits.
//
// The board only knows where the discs are. It does not know whose turn it
// is or how long a line has to be to win: those are rules of the game, and
// they live in Game (game.hpp).
//
// Changed from step 1: the size is chosen when the board is made, and the
// top disc of a column can be taken off again (for undo).
#pragma once

#include <string>
#include <vector>

namespace c4 {

// [snippet:cell]
// What one cell of the board holds. A cell above the top disc of its column
// is empty.
enum class Cell { empty, red, yellow };
// [/snippet:cell]

// [snippet:board]
// A board `columns` wide and `rows` high. Columns are numbered from 0 at
// the left and rows from 0 at the bottom, so (column 0, row 0) is the
// bottom-left cell.
//
// Each column is stored as a stack of the discs in it, bottom disc first.
// A disc always falls to the lowest free cell, so a column never has a gap:
// dropping a disc is a push_back, taking the top disc off is a pop_back,
// and the height of a column is the size of its stack.
class Board {
public:
    // The smallest and largest number of columns, and of rows, allowed.
    // These are this example's choice, not a rule of the game. Below 4
    // there is hardly a game. Above 10 columns, the column numbers under
    // the text picture would need two digits and would no longer line up.
    // Rows are not numbered, but use the same limits to keep the rule
    // simple.
    static constexpr int min_size = 4;
    static constexpr int max_size = 10;

    // Makes an empty board. Throws std::invalid_argument if columns or rows
    // is outside min_size to max_size.
    Board(int columns, int rows);

    [[nodiscard]] int columns() const { return columns_; }
    [[nodiscard]] int rows() const { return rows_; }

    // True if column is one of 0 to columns() - 1.
    [[nodiscard]] bool has_column(int column) const;
    // True if the column is empty. The column must exist.
    [[nodiscard]] bool column_empty(int column) const;
    // True if the column already holds rows() discs. The column must exist.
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

    // Takes the top disc off column (the reverse of drop). Throws
    // std::out_of_range if the column does not exist, and std::logic_error
    // if it is empty.
    void lift(int column);

    // The length of the longest straight line of same-colour discs that
    // passes through (column, row), in any of the four directions
    // (across, up, and the two diagonals). 0 if that cell is empty.
    [[nodiscard]] int longest_line_through(int column, int row) const;

private:
    [[nodiscard]] bool inside(int column, int row) const;
    [[nodiscard]] int count_from(int column, int row, int column_step, int row_step) const;
    [[nodiscard]] const std::vector<Cell>& stack(int column) const;

    int columns_;
    int rows_;
    // stacks_[c] holds the discs in column c, bottom first. A std::vector
    // rather than step 1's std::array, because the number of columns is now
    // known only when the program runs.
    std::vector<std::vector<Cell>> stacks_;
};
// [/snippet:board]

// The board as text, top row first, for the demo and for reading test
// failures: '.' is empty, 'R' is red, 'Y' is yellow, and the last line
// numbers the columns.
[[nodiscard]] std::string to_text(const Board& board);

}  // namespace c4
