#pragma once

namespace chess {

// [snippet:piece]
// The two sides. White moves first.
enum class Color { white, black };

[[nodiscard]] constexpr Color opposite(Color color) {
    return color == Color::white ? Color::black : Color::white;
}

// The six kinds of piece. The rules of chess fix this set, so it is a
// closed enum, and every rule that depends on the kind (how it moves,
// what a pawn may become, its letter in notation) is a switch over it.
//
// Why an enum and not a class hierarchy (a Piece base with a virtual
// moves() in Knight, Bishop, ...):
// - A move depends on more than the piece: on the whole board, the side
//   to move, castling rights, and the en passant square. A Knight object
//   would need all of that passed in, so the rules would live in
//   Position anyway.
// - Promotion turns a pawn into a queen. With values that is one
//   assignment; with objects it is deleting one and allocating another.
// - A board of values copies with one assignment. Trying a move on a copy
//   (the legality test), undo, and the tests all rely on that.
// A hierarchy fits when the set of kinds is open: a variant-chess program
// that loads fairy pieces from plugins, where adding a kind must not mean
// editing every switch. std::variant<Pawn, Knight, ...> sits between the
// two: values, but one type per kind. It pays off when kinds carry
// different data; here none does.
enum class Kind { pawn, knight, bishop, rook, queen, king };

// A piece is just a colour and a kind: a small value, copied freely.
// There is no "has moved" flag: the only rules that need one (castling
// and the pawn's double step) are kept by Position as castling rights and
// by the pawn's rank.
struct Piece {
    Color color = Color::white;
    Kind kind = Kind::pawn;
    friend constexpr bool operator==(Piece, Piece) = default;
};
// [/snippet:piece]

[[nodiscard]] constexpr const char* to_string(Color color) {
    return color == Color::white ? "White" : "Black";
}

[[nodiscard]] constexpr const char* to_string(Kind kind) {
    switch (kind) {
        case Kind::pawn: return "pawn";
        case Kind::knight: return "knight";
        case Kind::bishop: return "bishop";
        case Kind::rook: return "rook";
        case Kind::queen: return "queen";
        case Kind::king: return "king";
    }
    return "?";  // not reached: the switch covers every kind
}

// The capital letter used for the kind in FEN and in algebraic notation
// (N for knight, because K is the king).
[[nodiscard]] constexpr char letter(Kind kind) {
    switch (kind) {
        case Kind::pawn: return 'P';
        case Kind::knight: return 'N';
        case Kind::bishop: return 'B';
        case Kind::rook: return 'R';
        case Kind::queen: return 'Q';
        case Kind::king: return 'K';
    }
    return '?';  // not reached
}

}  // namespace chess
