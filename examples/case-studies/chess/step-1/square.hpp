#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace chess {

// [snippet:square]
// One of the 64 squares, stored as an index: 0 is a1, 1 is b1, ... 7 is
// h1, 8 is a2, ... 63 is h8. So index = rank * 8 + file, where file 0..7
// means a..h and rank 0..7 means the ranks 1..8 printed on a board.
// A value type: two ints' worth of meaning in one, copied freely.
struct Square {
    int index = 0;

    [[nodiscard]] constexpr int file() const { return index % 8; }
    [[nodiscard]] constexpr int rank() const { return index / 8; }
    friend constexpr bool operator==(Square, Square) = default;
};

// The square on file 0..7 and rank 0..7 (both checked by the caller).
[[nodiscard]] constexpr Square square_at(int file, int rank) { return Square{rank * 8 + file}; }

// The square reached from `from` by moving file_step files right and
// rank_step ranks up (negative steps go left and down), or empty if that
// leaves the board. Working on file and rank, not on the index, is what
// stops a step right from h4 wrapping round to a5.
[[nodiscard]] constexpr std::optional<Square> step(Square from, int file_step, int rank_step) {
    const int file = from.file() + file_step;
    const int rank = from.rank() + rank_step;
    if (file < 0 || file > 7 || rank < 0 || rank > 7) return std::nullopt;
    return square_at(file, rank);
}
// [/snippet:square]

// Reads a square such as "e4": a file letter a..h, then a rank digit
// 1..8. Anything else, including capitals and extra characters, gives an
// empty optional.
[[nodiscard]] inline std::optional<Square> parse_square(std::string_view text) {
    if (text.size() != 2) return std::nullopt;
    const char file = text[0];
    const char rank = text[1];
    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') return std::nullopt;
    return square_at(file - 'a', rank - '1');  // 'c' - 'a' is 2, the third file
}

// "e4" for the square on file 4, rank 3.
[[nodiscard]] inline std::string to_string(Square square) {
    // char + int is an int, so static_cast turns each back into a char.
    return {static_cast<char>('a' + square.file()), static_cast<char>('1' + square.rank())};
}

}  // namespace chess
