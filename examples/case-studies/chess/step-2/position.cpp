#include "position.hpp"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <stdexcept>

namespace chess {

namespace {

// A step on the board as (files right, ranks up).
struct Offset {
    int file;
    int rank;
};

constexpr std::array<Offset, 8> knight_jumps{
    {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}}};
constexpr std::array<Offset, 8> king_steps{
    {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}}};
constexpr std::array<Offset, 4> straight{{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};
constexpr std::array<Offset, 4> diagonal{{{1, 1}, {-1, 1}, {-1, -1}, {1, -1}}};

// +1 for White, whose pawns move up the board; -1 for Black.
constexpr int forward(Color color) { return color == Color::white ? 1 : -1; }

// The rank the king and rooks start on: 0 (rank 1) for White, 7 for Black.
constexpr int home_rank(Color color) { return color == Color::white ? 0 : 7; }

// Where the rook goes when the king castles with `king_move`: from the h-file
// to the f-file on the king side (king to g), from a to d on the queen side.
struct RookHop {
    Square from;
    Square to;
};
RookHop castling_rook(const Move& king_move) {
    const int rank = king_move.from.rank();
    const bool king_side = king_move.to.file() > king_move.from.file();
    return king_side ? RookHop{square_at(7, rank), square_at(5, rank)}
                     : RookHop{square_at(0, rank), square_at(3, rank)};
}

// Called with both squares of every move. Anything leaving or landing on a
// rook's corner means that rook has moved or been captured; anything
// leaving the king's square means the king has moved. Either loses the
// matching rights for good.
void lose_rights(CastlingRights& rights, Square square) {
    for (Color color : {Color::white, Color::black}) {
        const int rank = home_rank(color);
        SideRights& side = rights.of(color);
        if (square == square_at(4, rank)) side = SideRights{false, false};
        if (square == square_at(0, rank)) side.queen_side = false;
        if (square == square_at(7, rank)) side.king_side = false;
    }
}

// 'N' is a white knight, 'n' a black one; anything else is empty.
std::optional<Piece> piece_from_letter(char c) {
    const bool white = c >= 'A' && c <= 'Z';
    const char upper = white ? c : static_cast<char>(c - 'a' + 'A');
    const Color color = white ? Color::white : Color::black;
    for (Kind kind : {Kind::pawn, Kind::knight, Kind::bishop, Kind::rook, Kind::queen, Kind::king}) {
        if (letter(kind) == upper) return Piece{color, kind};
    }
    return std::nullopt;
}

char fen_letter(Piece piece) {
    const char upper = letter(piece.kind);
    return piece.color == Color::white ? upper : static_cast<char>(upper - 'A' + 'a');
}

// Reads a whole non-negative number; empty if `text` is anything else.
std::optional<int> parse_count(std::string_view text) {
    int value = 0;
    const char* end = text.data() + text.size();
    const auto [stop, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc{} || stop != end || value < 0) return std::nullopt;
    return value;
}

}  // namespace

Position Position::start() {
    return from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

// [snippet:from-fen]
Position Position::from_fen(std::string_view fen) {
    // A small helper that builds the exception to throw. [fen] copies the
    // view into the lambda, so every message can quote the input.
    const auto fail = [fen](const std::string& why) {
        return std::invalid_argument("bad FEN \"" + std::string(fen) + "\": " + why);
    };
    // Split at single spaces into the four or six fields.
    std::vector<std::string_view> fields;
    // find gives npos (the largest size_t) when no space is left, and
    // std::min turns that into the end of the text: the last field.
    for (std::size_t begin = 0; begin <= fen.size();) {
        const std::size_t end = std::min(fen.find(' ', begin), fen.size());
        fields.push_back(fen.substr(begin, end - begin));
        begin = end + 1;
    }
    if (fields.size() != 4 && fields.size() != 6) throw fail("expected 4 or 6 fields");

    Position position;
    position.castling_ = CastlingRights{{false, false}, {false, false}};  // only those listed

    // Field 1: the ranks from 8 down to 1, split by '/'. A digit stands for
    // that many empty squares; a letter for a piece.
    int rank = 7;
    int file = 0;
    for (const char c : fields[0]) {
        if (c == '/') {
            if (file != 8 || rank == 0) throw fail("each rank needs exactly 8 squares");
            --rank;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
            if (file > 8) throw fail("a rank is longer than 8 squares");
        } else {
            const std::optional<Piece> piece = piece_from_letter(c);
            if (!piece) throw fail(std::string("unknown piece letter '") + c + "'");
            if (file > 7) throw fail("a rank is longer than 8 squares");
            position.cell(square_at(file, rank)) = piece;
            ++file;
        }
    }
    if (rank != 0 || file != 8) throw fail("expected 8 ranks of 8 squares");

    // Field 2: whose turn it is.
    if (fields[1] == "w") {
        position.to_move_ = Color::white;
    } else if (fields[1] == "b") {
        position.to_move_ = Color::black;
    } else {
        throw fail("side to move must be w or b");
    }

    // Field 3: castling rights, "-" or some of KQkq. An empty field (two
    // spaces in a row) is refused, not read as "no rights".
    if (fields[2].empty()) throw fail("castling rights must be - or letters from KQkq");
    if (fields[2] != "-") {
        for (const char c : fields[2]) {
            switch (c) {
                case 'K': position.castling_.white.king_side = true; break;
                case 'Q': position.castling_.white.queen_side = true; break;
                case 'k': position.castling_.black.king_side = true; break;
                case 'q': position.castling_.black.queen_side = true; break;
                default: throw fail("castling rights must be - or letters from KQkq");
            }
        }
    }

    // Field 4: the en passant square, which lies behind a pawn the other
    // side just moved two squares: on rank 6 when White is to move, with a
    // black pawn just below it and the square it came from empty.
    if (fields[3] != "-") {
        const std::optional<Square> square = parse_square(fields[3]);
        const Color mover = opposite(position.to_move_);  // the side that made the double step
        const int expected_rank = mover == Color::black ? 5 : 2;
        if (!square || square->rank() != expected_rank) throw fail("bad en passant square");
        const int f = square->file();
        const int r = square->rank();
        const int ahead = forward(mover);  // the direction that pawn was moving
        if (position.at(*square) || position.at(square_at(f, r - ahead)) ||
            position.at(square_at(f, r + ahead)) != Piece{mover, Kind::pawn}) {
            throw fail("no pawn has just made a double step past the en passant square");
        }
        position.en_passant_ = square;
    }

    // Fields 5 and 6, if present: the half-move clock and the move number.
    if (fields.size() == 6) {
        const std::optional<int> halfmoves = parse_count(fields[4]);
        const std::optional<int> number = parse_count(fields[5]);
        if (!halfmoves || !number || *number < 1) throw fail("bad move counters");
        position.halfmove_clock_ = *halfmoves;
        position.fullmove_number_ = *number;
    }

    // The checks the rest of the class relies on. std::count compares every
    // cell (an optional) with an optional holding this side's king.
    for (Color color : {Color::white, Color::black}) {
        const auto kings = std::count(position.board_.begin(), position.board_.end(),
                                      std::optional<Piece>(Piece{color, Kind::king}));
        if (kings != 1) throw fail("each side needs exactly one king");
        const int home = home_rank(color);
        const SideRights rights = position.castling_.of(color);
        const bool king_home = position.at(square_at(4, home)) == Piece{color, Kind::king};
        if (rights.king_side &&
            (!king_home || position.at(square_at(7, home)) != Piece{color, Kind::rook})) {
            throw fail("a king-side castling right needs the king and rook at home");
        }
        if (rights.queen_side &&
            (!king_home || position.at(square_at(0, home)) != Piece{color, Kind::rook})) {
            throw fail("a queen-side castling right needs the king and rook at home");
        }
    }
    for (int f = 0; f < 8; ++f) {
        for (int edge : {0, 7}) {
            const std::optional<Piece> piece = position.at(square_at(f, edge));
            if (piece && piece->kind == Kind::pawn) throw fail("no pawn may stand on rank 1 or 8");
        }
    }
    if (position.in_check(opposite(position.to_move_))) {
        throw fail("the side that just moved is in check");
    }
    return position;
}
// [/snippet:from-fen]

std::string Position::to_fen() const {
    std::string fen;
    for (int rank = 7; rank >= 0; --rank) {
        int empty = 0;  // empty squares seen since the last piece on this rank
        for (int file = 0; file < 8; ++file) {
            const std::optional<Piece> piece = at(square_at(file, rank));
            if (!piece) {
                ++empty;
                continue;
            }
            if (empty > 0) fen += static_cast<char>('0' + empty);
            empty = 0;
            fen += fen_letter(*piece);
        }
        if (empty > 0) fen += static_cast<char>('0' + empty);
        if (rank > 0) fen += '/';
    }
    fen += to_move_ == Color::white ? " w " : " b ";
    std::string rights;
    if (castling_.white.king_side) rights += 'K';
    if (castling_.white.queen_side) rights += 'Q';
    if (castling_.black.king_side) rights += 'k';
    if (castling_.black.queen_side) rights += 'q';
    fen += rights.empty() ? "-" : rights;
    fen += ' ';
    fen += en_passant_ ? to_string(*en_passant_) : "-";
    fen += ' ' + std::to_string(halfmove_clock_) + ' ' + std::to_string(fullmove_number_);
    return fen;
}

// [snippet:attacked]
// The idea: look outwards from the square, as if it held each kind of
// piece in turn. A knight standing a knight's jump away attacks it; so
// does a rook or queen that is the first piece met along a rank or file;
// and so on. That is 8 + 8 + 8 short looks, not a scan of the whole board.
bool Position::attacked(Square square, Color by) const {
    // A pawn attacks the two squares diagonally ahead of it, so the
    // attacking pawn would stand one rank behind (from its own side's
    // point of view) and one file to either side.
    for (int side : {-1, 1}) {
        const std::optional<Square> from = step(square, side, -forward(by));
        if (from && at(*from) == Piece{by, Kind::pawn}) return true;
    }
    for (const Offset jump : knight_jumps) {
        const std::optional<Square> from = step(square, jump.file, jump.rank);
        if (from && at(*from) == Piece{by, Kind::knight}) return true;
    }
    for (const Offset one : king_steps) {
        const std::optional<Square> from = step(square, one.file, one.rank);
        if (from && at(*from) == Piece{by, Kind::king}) return true;
    }
    // Sliding pieces: walk each direction until the first piece (or the
    // edge). That piece attacks the square if it slides this way: `kind`
    // (rook on straight lines, bishop on diagonals) or a queen. The
    // parameter is `const auto&`, so the one lambda takes either array.
    const auto first_piece_slides = [&](const auto& directions, Kind kind) {
        for (const Offset dir : directions) {
            std::optional<Square> from = step(square, dir.file, dir.rank);
            while (from && !at(*from)) from = step(*from, dir.file, dir.rank);
            if (!from) continue;  // reached the edge: nothing on this line
            const std::optional<Piece> piece = at(*from);
            if (piece == Piece{by, kind} || piece == Piece{by, Kind::queen}) return true;
        }
        return false;
    };
    return first_piece_slides(straight, Kind::rook) || first_piece_slides(diagonal, Kind::bishop);
}
// [/snippet:attacked]

Square Position::king_square(Color color) const {
    for (int index = 0; index < 64; ++index) {
        if (at(Square{index}) == Piece{color, Kind::king}) return Square{index};
    }
    throw std::logic_error("no king on the board");  // from_fen refuses such a board
}

bool Position::in_check(Color color) const { return attacked(king_square(color), opposite(color)); }

void Position::add_target(Square from, Square to, std::vector<Move>& moves) const {
    const std::optional<Piece> target = at(to);
    if (!target || target->color != to_move_) moves.push_back(Move{from, to, std::nullopt});
}

// [snippet:pawn-moves]
void Position::add_pawn_moves(Square from, std::vector<Move>& moves) const {
    const int ahead = forward(to_move_);
    const int last_rank = home_rank(opposite(to_move_));  // rank 8 for White
    // Adds a move to `to`, or all four promotions if `to` is on the last rank.
    const auto add = [&](Square to) {
        if (to.rank() != last_rank) {
            moves.push_back(Move{from, to, std::nullopt});
            return;
        }
        for (Kind kind : {Kind::queen, Kind::rook, Kind::bishop, Kind::knight}) {
            moves.push_back(Move{from, to, kind});
        }
    };
    // Straight ahead only onto an empty square; two squares only from the
    // starting rank and only if both squares are empty.
    const std::optional<Square> one = step(from, 0, ahead);
    if (one && !at(*one)) {
        add(*one);
        const int start_rank = home_rank(to_move_) + ahead;  // rank 2 for White, 7 for Black
        const std::optional<Square> two = step(from, 0, 2 * ahead);
        if (from.rank() == start_rank && two && !at(*two)) add(*two);
    }
    // Diagonally ahead only to capture: an enemy piece there, or the en
    // passant square (empty, with the pawn to take beside this one).
    for (int side : {-1, 1}) {
        const std::optional<Square> to = step(from, side, ahead);
        if (!to) continue;
        const std::optional<Piece> target = at(*to);
        if (target) {
            if (target->color != to_move_) add(*to);
        } else if (en_passant_ == to) {
            add(*to);
        }
    }
}
// [/snippet:pawn-moves]

// [snippet:castling]
// Castling is the king's move two squares towards a rook; make() moves
// the rook. It is offered only if every condition holds:
// - the right still exists (neither the king nor that rook has moved, and
//   the rook was not captured), and the rook is in its corner;
// - every square between the king and the rook is empty;
// - the king is not in check now, and the square it passes over is not
//   attacked. The square it lands on is tested by legal_moves, as for any
//   king move ("not into check").
void Position::add_castling(Square from, std::vector<Move>& moves) const {
    const Color us = to_move_;
    const Color them = opposite(us);
    const int rank = home_rank(us);
    if (from != square_at(4, rank) || in_check(us)) return;
    const SideRights rights = castling_.of(us);
    const auto empty = [&](int file) { return !at(square_at(file, rank)); };
    // An optional, so that it compares directly with what at() returns.
    const std::optional<Piece> own_rook = Piece{us, Kind::rook};
    if (rights.king_side && at(square_at(7, rank)) == own_rook && empty(5) && empty(6) &&
        !attacked(square_at(5, rank), them)) {
        moves.push_back(Move{from, square_at(6, rank), std::nullopt});
    }
    // The queen side has three squares between; b1 must be empty but may
    // be attacked, because the king does not cross it.
    if (rights.queen_side && at(square_at(0, rank)) == own_rook && empty(1) && empty(2) &&
        empty(3) && !attacked(square_at(3, rank), them)) {
        moves.push_back(Move{from, square_at(2, rank), std::nullopt});
    }
}
// [/snippet:castling]

std::vector<Move> Position::pseudo_legal_moves() const {
    std::vector<Move> moves;
    moves.reserve(64);  // most positions have fewer; this avoids regrowing
    for (int index = 0; index < 64; ++index) {
        const Square from{index};
        const std::optional<Piece> piece = at(from);
        if (!piece || piece->color != to_move_) continue;
        // Knights and kings jump to each offset once.
        const auto jumps = [&](const auto& offsets) {
            for (const Offset o : offsets) {
                if (const std::optional<Square> to = step(from, o.file, o.rank)) {
                    add_target(from, *to, moves);
                }
            }
        };
        // Bishops, rooks, and queens slide until the edge or a piece; they
        // may take that piece if it is an enemy, and stop there either way.
        const auto slides = [&](const auto& directions) {
            for (const Offset dir : directions) {
                for (auto to = step(from, dir.file, dir.rank); to; to = step(*to, dir.file, dir.rank)) {
                    add_target(from, *to, moves);
                    if (at(*to)) break;
                }
            }
        };
        switch (piece->kind) {
            case Kind::pawn: add_pawn_moves(from, moves); break;
            case Kind::knight: jumps(knight_jumps); break;
            case Kind::bishop: slides(diagonal); break;
            case Kind::rook: slides(straight); break;
            case Kind::queen:
                slides(straight);
                slides(diagonal);
                break;
            case Kind::king:
                jumps(king_steps);
                add_castling(from, moves);
                break;
        }
    }
    return moves;
}

// [snippet:legal-moves]
// A pseudo-legal move is legal if, once made, the mover's own king is not
// attacked. Trying it on a copy keeps this function const and keeps the
// test simple: it covers pins, moving into check, a king walking along a
// checking line, and an en passant capture that uncovers a rank, all with
// the same one question.
std::vector<Move> Position::legal_moves() const {
    std::vector<Move> legal;
    for (const Move& move : pseudo_legal_moves()) {
        Position after = *this;
        after.make(move);
        if (!after.in_check(to_move_)) legal.push_back(move);
    }
    return legal;
}
// [/snippet:legal-moves]

bool Position::is_legal(const Move& move) const {
    const std::vector<Move> candidates = pseudo_legal_moves();
    if (std::find(candidates.begin(), candidates.end(), move) == candidates.end()) return false;
    Position after = *this;
    after.make(move);
    return !after.in_check(to_move_);
}

// [snippet:make]
MoveRecord Position::make(const Move& move) {
    // First, record everything this move may change.
    MoveRecord record;
    record.move = move;
    record.moved = *at(move.from);  // a pseudo-legal move starts on one of the mover's pieces
    record.captured = at(move.to);
    record.captured_on = move.to;
    record.castling_before = castling_;
    record.en_passant_before = en_passant_;
    record.halfmove_clock_before = halfmove_clock_;

    // Then work out which kind of move it is.
    const Piece piece = record.moved;
    const int file_change = move.to.file() - move.from.file();
    if (piece.kind == Kind::king && std::abs(file_change) == 2) {
        record.kind = MoveKind::castle;  // only castling moves a king two files
    } else if (piece.kind == Kind::pawn && file_change != 0 && !record.captured) {
        // A pawn moving diagonally onto an empty square: en passant. The
        // pawn it takes stands beside it, on the rank it came from.
        record.kind = MoveKind::en_passant;
        record.captured_on = square_at(move.to.file(), move.from.rank());
        record.captured = at(record.captured_on);
    } else if (move.promotion) {
        record.kind = MoveKind::promotion;
    }

    // Move the pieces. The captured square is cleared first because, for
    // en passant, it is not the square the pawn lands on.
    cell(record.captured_on).reset();
    cell(move.to) = move.promotion ? Piece{piece.color, *move.promotion} : piece;
    cell(move.from).reset();
    if (record.kind == MoveKind::castle) {
        const RookHop rook = castling_rook(move);
        cell(rook.to) = cell(rook.from);
        cell(rook.from).reset();
    }

    // Then the rest of the state. Only a double step leaves an en passant
    // square: the one the pawn passed over, halfway between from and to.
    en_passant_.reset();
    if (piece.kind == Kind::pawn && std::abs(move.to.rank() - move.from.rank()) == 2) {
        en_passant_ = square_at(move.from.file(), (move.from.rank() + move.to.rank()) / 2);
    }
    // The fifty-move rule counts half-moves since the last capture or pawn move.
    halfmove_clock_ = (piece.kind == Kind::pawn || record.captured) ? 0 : halfmove_clock_ + 1;
    lose_rights(castling_, move.from);
    lose_rights(castling_, move.to);
    if (piece.color == Color::black) ++fullmove_number_;  // a move number covers both sides
    to_move_ = opposite(to_move_);
    return record;
}
// [/snippet:make]

// [snippet:unmake]
// The reverse of make, in the reverse order, using only the record: no
// searching, and no guessing what was captured or which rights there were.
void Position::unmake(const MoveRecord& record) {
    const Move& move = record.move;
    to_move_ = record.moved.color;
    if (record.moved.color == Color::black) --fullmove_number_;
    cell(move.from) = record.moved;  // a pawn again, if it had promoted
    cell(move.to).reset();
    cell(record.captured_on) = record.captured;  // nullopt when nothing was taken
    if (record.kind == MoveKind::castle) {
        const RookHop rook = castling_rook(move);
        cell(rook.from) = cell(rook.to);
        cell(rook.to).reset();
    }
    castling_ = record.castling_before;
    en_passant_ = record.en_passant_before;
    halfmove_clock_ = record.halfmove_clock_before;
}
// [/snippet:unmake]

// [snippet:perft]
std::uint64_t perft(Position& position, int depth) {
    if (depth <= 0) return 1;  // a leaf: this position itself
    std::uint64_t leaves = 0;
    for (const Move& move : position.legal_moves()) {
        const MoveRecord record = position.make(move);
        leaves += perft(position, depth - 1);
        position.unmake(record);
    }
    return leaves;
}
// [/snippet:perft]

std::string diagram(const Position& position) {
    std::string text;
    for (int rank = 7; rank >= 0; --rank) {
        text += static_cast<char>('1' + rank);
        for (int file = 0; file < 8; ++file) {
            const std::optional<Piece> piece = position.at(square_at(file, rank));
            text += ' ';
            text += piece ? fen_letter(*piece) : '.';
        }
        text += '\n';
    }
    text += "  a b c d e f g h\n";
    return text;
}

}  // namespace chess
