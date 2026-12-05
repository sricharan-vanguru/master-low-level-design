#include "board.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>

namespace c4 {

bool Board::has_column(int column) const { return column >= 0 && column < columns; }

bool Board::column_full(int column) const {
    // The stack size is the number of discs in the column (see the class
    // comment), so the column is full once it holds `rows` discs.
    return static_cast<int>(stack(column).size()) == rows;
}

bool Board::full() const {
    // Assume the board is full, and look for a column that is not.
    for (int column = 0; column < columns; ++column) {
        if (!column_full(column)) return false;
    }
    return true;
}

bool Board::inside(int column, int row) const {
    return has_column(column) && row >= 0 && row < rows;
}

Cell Board::at(int column, int row) const {
    if (!inside(column, row)) throw std::out_of_range("cell is outside the board");
    const std::vector<Cell>& discs = stack(column);
    // Rows at or above the column's height hold no disc yet.
    if (row >= static_cast<int>(discs.size())) return Cell::empty;
    return discs[static_cast<std::size_t>(row)];
}

int Board::drop(int column, Cell disc) {
    if (!has_column(column)) throw std::out_of_range("no such column");
    if (column_full(column)) throw std::logic_error("column is full");
    if (disc == Cell::empty) throw std::logic_error("cannot drop an empty cell");
    std::vector<Cell>& discs = stacks_[static_cast<std::size_t>(column)];
    discs.push_back(disc);
    // The new disc is the last one in the stack, so its row is size - 1.
    return static_cast<int>(discs.size()) - 1;
}

// [snippet:count-from]
// Counts the same-colour discs next to (column, row) in one direction,
// not counting (column, row) itself. Each step moves column_step columns
// and row_step rows; for example (1, 0) walks right and (-1, -1) walks down
// and to the left. The walk stops at the edge of the board, at an empty
// cell, or at a disc of the other colour.
int Board::count_from(int column, int row, int column_step, int row_step) const {
    const Cell colour = at(column, row);
    int count = 0;
    int c = column + column_step;
    int r = row + row_step;
    // inside is checked first, so at() is never asked about a cell off the
    // board.
    while (inside(c, r) && at(c, r) == colour) {
        ++count;
        c += column_step;
        r += row_step;
    }
    return count;
}
// [/snippet:count-from]

// [snippet:longest-line]
// A line through the newest disc must contain that disc, so we only need to
// look outwards from it, not search the whole board. A line can run in four
// directions. For each one we count both ways from the disc: a move can
// complete a line at its end (R R R + R) or in its middle (R R + R R).
int Board::longest_line_through(int column, int row) const {
    if (at(column, row) == Cell::empty) return 0;

    // One step in each direction, as (columns, rows). The opposite
    // directions (left, down, and so on) are covered by negating the step,
    // so four are enough.
    struct Direction {
        int column_step;
        int row_step;
    };
    static constexpr std::array<Direction, 4> directions{{
        {1, 0},   // across
        {0, 1},   // up and down
        {1, 1},   // diagonal rising to the right
        {1, -1},  // diagonal falling to the right
    }};

    int longest = 0;
    for (const Direction& d : directions) {
        // The disc itself, plus the run on each side of it.
        const int length = 1 + count_from(column, row, d.column_step, d.row_step) +
                           count_from(column, row, -d.column_step, -d.row_step);
        longest = std::max(longest, length);
    }
    return longest;
}
// [/snippet:longest-line]

const std::vector<Cell>& Board::stack(int column) const {
    if (!has_column(column)) throw std::out_of_range("no such column");
    // static_cast: the array is indexed by an unsigned std::size_t, and
    // column is known here to be 0 or more.
    return stacks_[static_cast<std::size_t>(column)];
}

std::string to_text(const Board& board) {
    std::string text;
    // Print the top row first, so the picture looks like the real board.
    for (int row = Board::rows - 1; row >= 0; --row) {
        for (int column = 0; column < Board::columns; ++column) {
            const Cell cell = board.at(column, row);
            // Two ?: in a row read as: red gives 'R', else yellow gives 'Y',
            // else '.'.
            text += cell == Cell::red ? 'R' : cell == Cell::yellow ? 'Y' : '.';
            if (column + 1 < Board::columns) text += ' ';
        }
        text += '\n';
    }
    for (int column = 0; column < Board::columns; ++column) {
        text += std::to_string(column);
        if (column + 1 < Board::columns) text += ' ';
    }
    text += '\n';
    return text;
}

}  // namespace c4
