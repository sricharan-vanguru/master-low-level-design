// #pragma once: if several files include this header, its contents are
// compiled only once, so Board is not defined twice.
#pragma once

#include <array>
#include <cstddef>
#include <optional>

namespace tic_tac_toe {

// The two marks a player can put on the board. `enum class` (rather than
// plain `enum`) keeps the names inside the type, so you write Mark::x,
// and stops a Mark from being mixed up with an int by accident.
enum class Mark { x, o };

// The player who moves next: X after O, O after X. `?:` reads "if the
// condition is true, the first value, otherwise the second". [[nodiscard]]
// asks the compiler to warn if a caller ignores the result, which would
// always be a mistake for a function like this. constexpr allows it to be
// worked out at compile time when the argument is known.
[[nodiscard]] constexpr Mark other(Mark mark) { return mark == Mark::x ? Mark::o : Mark::x; }

// [snippet:board]
// The 3 x 3 grid. It knows about cells and lines, and nothing about turns or
// who is winning the game. Owns its cells by value.
class Board {
public:
    // One number for the side length, shared by every Board (static) and
    // fixed when the program is compiled (constexpr).
    static constexpr int size = 3;

    // True if (row, col) is on the board: each of row and col is 0, 1, or
    // 2. Static because it needs no particular board to answer.
    [[nodiscard]] static bool in_bounds(int row, int col) {
        return row >= 0 && row < size && col >= 0 && col < size;
    }

    // What is in a cell: a Mark, or "nothing" for an empty cell. The return
    // type std::optional<Mark> is a box that either holds a Mark or is
    // empty (std::nullopt), which says "maybe no mark" in the type itself.
    // `const` after the brackets promises the function does not change the
    // board. Throws std::out_of_range unless in_bounds(row, col).
    [[nodiscard]] std::optional<Mark> mark_at(int row, int col) const;
    // An empty optional converts to false, so !mark_at(...) is true for an
    // empty cell. Throws std::out_of_range unless in_bounds(row, col), like
    // mark_at.
    [[nodiscard]] bool is_empty(int row, int col) const { return !mark_at(row, col); }

    // Throws std::logic_error unless the cell is in bounds and empty.
    void place(int row, int col, Mark mark);

    [[nodiscard]] bool is_full() const;

    // True if `mark` fills a whole row, column, or diagonal.
    [[nodiscard]] bool has_line(Mark mark) const;

private:
    // Nine cells in one fixed-size array, row by row: cell (row, col) is at
    // index row * size + col. Each cell is an optional Mark, and a new
    // optional is empty (std::nullopt); the `{}` makes it explicit that every
    // cell starts empty. The board owns its
    // cells by value: no pointers, nothing to free.
    std::array<std::optional<Mark>, size * size> cells_{};
};
// [/snippet:board]

}  // namespace tic_tac_toe
