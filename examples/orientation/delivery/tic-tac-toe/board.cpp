#include "board.hpp"

#include <algorithm>
#include <stdexcept>

namespace tic_tac_toe {

// The cells are stored in one flat array of 9, not a 3 x 3 grid, so a
// (row, col) pair is turned into one index: row * size + col. Row 0 uses
// indexes 0..2, row 1 uses 3..5, row 2 uses 6..8. static_cast<std::size_t>
// converts the int to the unsigned type that array indexes use; it is safe
// because in_bounds has already ruled out negative numbers.
std::optional<Mark> Board::mark_at(int row, int col) const {
    if (!in_bounds(row, col)) throw std::out_of_range("cell is outside the board");
    return cells_[static_cast<std::size_t>(row * size + col)];
}

// Puts a mark in an empty cell. Checking first and throwing means the
// board can never hold two marks in one cell, whatever the caller does.
void Board::place(int row, int col, Mark mark) {
    if (!in_bounds(row, col) || !is_empty(row, col)) {
        throw std::logic_error("place() needs an empty cell on the board");
    }
    cells_[static_cast<std::size_t>(row * size + col)] = mark;
}

// The board is full when every cell holds a mark. std::all_of asks the
// small function (a lambda) about each cell in turn and returns true only
// if it said yes for all of them. cell.has_value() is true when the
// std::optional holds a Mark, and false when the cell is empty.
bool Board::is_full() const {
    return std::all_of(cells_.begin(), cells_.end(), [](const auto& cell) { return cell.has_value(); });
}

// [snippet:has-line]
// Does `mark` fill a whole row, a whole column, or one of the two
// diagonals? One pass over i = 0, 1, 2 checks row i, column i, and the
// diagonal cells on step i, so no line is visited twice.
bool Board::has_line(Mark mark) const {
    // A small helper, so the loops read like English: is(r, c) means "does
    // the cell at row r, column c hold this mark?". It is a lambda: [&]
    // lets it use `mark` and this board without copying them. An empty
    // cell is std::nullopt, which never equals a Mark, so it counts as no.
    const auto is = [&](int row, int col) { return mark_at(row, col) == mark; };

    // Start by assuming each diagonal is complete, and let a single cell
    // that does not match prove otherwise. Once a flag is false, `&&`
    // keeps it false: false && anything is false.
    bool diagonal = true;       // top-left to bottom-right: (0,0) (1,1) (2,2)
    bool anti_diagonal = true;  // top-right to bottom-left: (0,2) (1,1) (2,0)

    for (int i = 0; i < size; ++i) {
        // The same "assume yes, look for a no" idea, for row i and column i.
        bool row_full = true;
        bool col_full = true;
        for (int j = 0; j < size; ++j) {
            row_full = row_full && is(i, j);  // along row i:   (i,0) (i,1) (i,2)
            col_full = col_full && is(j, i);  // down column i: (0,i) (1,i) (2,i)
        }
        if (row_full || col_full) return true;  // a line is found: stop early

        // On step i, the main diagonal's cell is (i, i), and the other
        // diagonal's is (i, size - 1 - i): (0,2), then (1,1), then (2,0).
        diagonal = diagonal && is(i, i);
        anti_diagonal = anti_diagonal && is(i, size - 1 - i);
    }
    // No row or column was full; only a diagonal can still make a line.
    return diagonal || anti_diagonal;
}
// [/snippet:has-line]

}  // namespace tic_tac_toe
