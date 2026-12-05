#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "move.hpp"
#include "piece.hpp"
#include "square.hpp"

namespace chess {

// What one side may still do: castle on the king side (with the rook from
// the h-file) and on the queen side (with the rook from the a-file). A
// right is lost for good when the king or that rook moves, or the rook is
// captured. The other conditions (empty squares between, no check) are
// tested each time castling is tried.
struct SideRights {
    bool king_side = true;
    bool queen_side = true;
    friend constexpr bool operator==(SideRights, SideRights) = default;
};

struct CastlingRights {
    SideRights white;
    SideRights black;

    [[nodiscard]] SideRights& of(Color color) { return color == Color::white ? white : black; }
    [[nodiscard]] const SideRights& of(Color color) const {
        return color == Color::white ? white : black;
    }
    friend constexpr bool operator==(const CastlingRights&, const CastlingRights&) = default;
};

// The four kinds of move that make and unmake treat differently.
enum class MoveKind { normal, castle, en_passant, promotion };

// [snippet:move-record]
// Everything needed to put the position back exactly as it was before one
// move. Position::make returns it and Position::unmake takes it back.
// This is the Command idea (a request that can be undone) as a plain
// value. A Command class hierarchy (a MoveCommand base with virtual
// execute and undo, one subclass per kind of move) would buy nothing here:
// the four kinds are fixed by the rules and differ by a few lines in
// make and unmake, while a record is copyable and comparable, sits in a
// std::vector with no allocation per move, and can be replayed (step 2
// writes PGN from it). A hierarchy fits when the set of commands is open,
// as in an editor whose plugins add their own.
struct MoveRecord {
    Move move;
    MoveKind kind = MoveKind::normal;
    Piece moved;                          // as it stood on move.from: a pawn when promoting
    std::optional<Piece> captured;        // the piece taken, if any
    Square captured_on;                   // where it stood: move.to, except for en passant
    CastlingRights castling_before;       // rights before the move (it may lose some)
    std::optional<Square> en_passant_before;
    int halfmove_clock_before = 0;

    friend bool operator==(const MoveRecord&, const MoveRecord&) = default;
};
// [/snippet:move-record]

// [snippet:position]
// The whole state of a game that the rules need: where every piece is,
// whose turn it is, the castling rights, the en passant square, and the
// two counters FEN records. It is a value: copying it copies the game at
// that moment, and two positions compare equal only if all of that is
// equal.
//
// It knows the rules of movement: which moves are legal, whether a square
// is attacked, and how to make and unmake a move. It does not know about
// turns being refused, game results, or history: that is Game's job.
class Position {
public:
    // The standard starting position, White to move.
    [[nodiscard]] static Position start();

    // Reads Forsyth-Edwards Notation, the usual one-line text for a
    // position, e.g. the start is
    //   "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
    // (ranks 8 down to 1, side to move, castling rights, en passant
    // square, half-moves since a capture or pawn move, move number).
    // The last two fields may be left out. Throws std::invalid_argument
    // for text that is malformed or for a position the rules cannot reach
    // in the ways this class depends on: not exactly one king a side, a
    // pawn on the first or last rank, the side not to move in check, or a
    // castling right without its king and rook at home.
    [[nodiscard]] static Position from_fen(std::string_view fen);
    [[nodiscard]] std::string to_fen() const;

    [[nodiscard]] std::optional<Piece> at(Square square) const {
        return board_[static_cast<std::size_t>(square.index)];
    }
    [[nodiscard]] Color to_move() const { return to_move_; }
    [[nodiscard]] const CastlingRights& castling() const { return castling_; }
    // The square a pawn may capture onto en passant: the one a pawn just
    // passed over with its double step. Empty after any other move.
    [[nodiscard]] std::optional<Square> en_passant() const { return en_passant_; }
    [[nodiscard]] int halfmove_clock() const { return halfmove_clock_; }
    [[nodiscard]] int fullmove_number() const { return fullmove_number_; }

    // True if a piece of colour `by` attacks `square` (whether or not
    // anything stands there, and whether or not that piece is pinned).
    [[nodiscard]] bool attacked(Square square, Color by) const;
    [[nodiscard]] Square king_square(Color color) const;
    [[nodiscard]] bool in_check(Color color) const;

    // Every move the side to move could make if leaving its own king in
    // check were allowed ("pseudo-legal"). Castling is included only when
    // the rights, the empty squares, and "not out of or through check"
    // all hold; "not into check" is left to legal_moves like any move.
    [[nodiscard]] std::vector<Move> pseudo_legal_moves() const;
    // The pseudo-legal moves that do not leave the mover's king attacked.
    [[nodiscard]] std::vector<Move> legal_moves() const;
    // True if `move` is a pseudo-legal move here and leaves the mover's
    // king safe. Promotions must name the piece.
    [[nodiscard]] bool is_legal(const Move& move) const;

    // Plays `move`, which must be pseudo-legal here (unchecked: Game
    // checks first), and returns the record that unmake needs.
    MoveRecord make(const Move& move);
    // Takes back the last move made: `record` must be the one make
    // returned for it, and moves must be unmade in reverse order.
    void unmake(const MoveRecord& record);

    friend bool operator==(const Position&, const Position&) = default;

private:
    Position() = default;  // an empty board; start and from_fen fill it

    std::optional<Piece>& cell(Square square) {
        return board_[static_cast<std::size_t>(square.index)];
    }
    void add_target(Square from, Square to, std::vector<Move>& moves) const;
    void add_pawn_moves(Square from, std::vector<Move>& moves) const;
    void add_castling(Square from, std::vector<Move>& moves) const;

    std::array<std::optional<Piece>, 64> board_{};  // empty squares hold nullopt
    Color to_move_ = Color::white;
    CastlingRights castling_;
    std::optional<Square> en_passant_;
    int halfmove_clock_ = 0;
    int fullmove_number_ = 1;
};
// [/snippet:position]

// Counts the leaf positions of the tree of legal moves `depth` plies deep
// (perft, "performance test"). Published counts for well-known positions
// make it the standard check of a move generator. It makes and unmakes
// every move, so it checks unmake as well. `position` is left as it was.
[[nodiscard]] std::uint64_t perft(Position& position, int depth);

// The board as eight lines of text, rank 8 at the top: capital letters
// for White, small for Black, '.' for an empty square.
[[nodiscard]] std::string diagram(const Position& position);

}  // namespace chess
