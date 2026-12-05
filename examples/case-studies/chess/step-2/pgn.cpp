#include "pgn.hpp"

#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

namespace chess {

namespace {

// A tag value goes between double quotes, so a quote or a backslash
// inside it is written with a backslash before it.
std::string escaped(const std::string& value) {
    std::string out;
    for (const char c : value) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out;
}

}  // namespace

// [snippet:san]
std::string to_san(const Position& before, const Move& move) {
    const Piece piece = *before.at(move.from);  // a legal move starts on the mover's piece
    const int file_change = move.to.file() - move.from.file();
    std::string san;
    if (piece.kind == Kind::king && std::abs(file_change) == 2) {
        san = file_change > 0 ? "O-O" : "O-O-O";  // castling has its own symbols
    } else {
        // En passant lands on an empty square but is still a capture.
        const bool capture = before.at(move.to).has_value() ||
                             (piece.kind == Kind::pawn && file_change != 0);
        if (piece.kind == Kind::pawn) {
            // A pawn has no letter; a capturing pawn names the file it left
            // (exd5), which is always enough to tell two pawns apart.
            if (capture) san += static_cast<char>('a' + move.from.file());
        } else {
            san += letter(piece.kind);
            // Other pieces of the same kind and colour that could legally go
            // to the same square. Each promotion of one pawn is a separate
            // legal move, but pawns never get here.
            bool any_other = false;
            bool same_file = false;  // one of them is on the mover's file
            bool same_rank = false;  // one of them is on the mover's rank
            for (const Move& other : before.legal_moves()) {
                if (other.to != move.to || other.from == move.from) continue;
                if (before.at(other.from) != piece) continue;
                any_other = true;
                same_file = same_file || other.from.file() == move.from.file();
                same_rank = same_rank || other.from.rank() == move.from.rank();
            }
            // Prefer the file; use the rank if the file is shared; use both
            // if each is shared with some other piece.
            const std::string from = to_string(move.from);  // e.g. "b1": file then rank
            if (any_other && !same_file) {
                san += from[0];
            } else if (any_other && !same_rank) {
                san += from[1];
            } else if (any_other) {
                san += from;
            }
        }
        if (capture) san += 'x';
        san += to_string(move.to);
        if (move.promotion) {
            san += '=';
            san += letter(*move.promotion);
        }
    }
    // Check or mate: look at the position after the move.
    Position after = before;
    after.make(move);
    if (after.in_check(after.to_move())) san += after.legal_moves().empty() ? '#' : '+';
    return san;
}
// [/snippet:san]

std::string result_token(GameState state) {
    switch (state) {
        case GameState::in_progress: return "*";
        case GameState::white_wins:
        case GameState::white_wins_on_time: return "1-0";
        case GameState::black_wins:
        case GameState::black_wins_on_time: return "0-1";
        case GameState::draw_by_stalemate:
        case GameState::draw_by_fifty_moves:
        case GameState::draw_on_time: return "1/2-1/2";
    }
    return "*";  // not reached
}

// [snippet:to-pgn]
std::string to_pgn(const Game& game, const PgnTags& tags) {
    std::string out;
    // Writes one tag line. [&out] lets the lambda append to `out` itself,
    // not to a copy.
    const auto tag = [&out](const std::string& name, const std::string& value) {
        out += "[" + name + " \"" + escaped(value) + "\"]\n";
    };
    const std::string result = result_token(game.state());
    // The Seven Tag Roster, in the order the standard fixes.
    tag("Event", tags.event);
    tag("Site", tags.site);
    tag("Date", tags.date);
    tag("Round", tags.round);
    tag("White", tags.white);
    tag("Black", tags.black);
    tag("Result", result);
    // An if with a declaration: `control` exists only inside, and the
    // branch runs only when it holds a value (a timed game).
    if (const std::optional<TimeControl> control = game.time_control()) {
        // Seconds, then "+" and the increment in seconds: "300+2".
        tag("TimeControl",
            std::to_string(control->base.count()) + "+" + std::to_string(control->increment.count()));
    }
    if (!(game.start_position() == Position::start())) {
        tag("SetUp", "1");
        tag("FEN", game.start_position().to_fen());
    }
    if (ended_on_time(game.state())) tag("Termination", "time forfeit");
    out += "\n";

    // The movetext as tokens: "1." before each White move, "N..." before a
    // Black move only if it comes first, each move in SAN, then the result.
    // SAN depends on the position before each move, so the history is
    // replayed from the start position.
    std::vector<std::string> tokens;
    Position replay = game.start_position();
    for (const MoveRecord& record : game.history()) {
        const std::string number = std::to_string(replay.fullmove_number());
        if (replay.to_move() == Color::white) {
            tokens.push_back(number + ".");
        } else if (tokens.empty()) {
            tokens.push_back(number + "...");
        }
        tokens.push_back(to_san(replay, record.move));
        replay.make(record.move);
    }
    tokens.push_back(result);

    // Fill lines with tokens separated by single spaces, starting a new
    // line before any token that would make the line longer than 79.
    std::string line;
    for (const std::string& token : tokens) {
        if (!line.empty() && line.size() + 1 + token.size() > 79) {
            out += line + "\n";
            line.clear();
        }
        if (!line.empty()) line += ' ';
        line += token;
    }
    out += line + "\n";
    return out;
}
// [/snippet:to-pgn]

}  // namespace chess
