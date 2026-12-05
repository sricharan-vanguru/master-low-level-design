#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "piece.hpp"
#include "square.hpp"

namespace chess {

// [snippet:move]
// A move as a player asks for it: from one square to another, and, only
// when a pawn reaches the last rank, what it becomes. Castling is the
// king's move (e1g1), and en passant is the pawn's move to the empty
// square behind the pawn it takes (e5d6); Position works out the rest.
// A Move says nothing about whether it is legal: Game checks that.
struct Move {
    Square from;
    Square to;
    std::optional<Kind> promotion;  // queen, rook, bishop, or knight

    friend bool operator==(const Move&, const Move&) = default;
};
// [/snippet:move]

// [snippet:parse-move]
// Reads coordinate notation: four characters for the two squares ("e2e4")
// and, for a promotion, a fifth: q, r, b, or n ("e7e8q"). Returns empty
// for anything else: the wrong length, a square off the board, capitals,
// or another letter (a pawn may not become a king or stay a pawn).
// Whether the move is legal is not checked here.
[[nodiscard]] inline std::optional<Move> parse_move(std::string_view text) {
    if (text.size() != 4 && text.size() != 5) return std::nullopt;
    const std::optional<Square> from = parse_square(text.substr(0, 2));
    const std::optional<Square> to = parse_square(text.substr(2, 2));
    if (!from || !to) return std::nullopt;
    Move move{*from, *to, std::nullopt};
    if (text.size() == 5) {
        switch (text[4]) {
            case 'q': move.promotion = Kind::queen; break;
            case 'r': move.promotion = Kind::rook; break;
            case 'b': move.promotion = Kind::bishop; break;
            case 'n': move.promotion = Kind::knight; break;
            default: return std::nullopt;
        }
    }
    return move;
}
// [/snippet:parse-move]

// The same notation back: "e2e4", or "e7e8q" for a promotion.
[[nodiscard]] inline std::string to_string(const Move& move) {
    std::string text = to_string(move.from) + to_string(move.to);
    if (move.promotion) {
        // 'Q' - 'A' + 'a' is 'q': the lower-case form of the letter.
        text += static_cast<char>(letter(*move.promotion) - 'A' + 'a');
    }
    return text;
}

}  // namespace chess
