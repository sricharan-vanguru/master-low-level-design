#include "game.hpp"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace chess {

namespace {

Verdict refuse(Refusal why, std::string text) { return Verdict{why, std::move(text)}; }

}  // namespace

Game::Game() : Game(Position::start()) {}

Game::Game(Position start) : position_(std::move(start)) { update_state(); }

std::vector<Move> Game::legal_moves() const {
    if (state_ != GameState::in_progress) return {};
    return position_.legal_moves();
}

// [snippet:check]
// The checks run from the cheapest and most general to the most specific,
// so each refusal names the first rule broken. The idea for the last one
// is "try it and look": make the move on a copy and see if the king is
// attacked.
Verdict Game::check(const Move& move) const {
    const std::string what = to_string(move) + ": ";
    if (state_ != GameState::in_progress) {
        return refuse(Refusal::game_over, what + "the game is over (" + to_string(state_) + ")");
    }
    const std::optional<Piece> piece = position_.at(move.from);
    if (!piece) {
        return refuse(Refusal::empty_square, what + "there is no piece on " + to_string(move.from));
    }
    const Color us = position_.to_move();
    if (piece->color != us) {
        return refuse(Refusal::not_your_piece, what + "it is " + to_string(us) + "'s turn");
    }

    // A king moving two files along its home rank from its starting square
    // is trying to castle. Each condition gets its own reason, in the order
    // a player would check them.
    const int home = us == Color::white ? 0 : 7;
    const bool castling = piece->kind == Kind::king && move.from == square_at(4, home) &&
                          move.to.rank() == home && std::abs(move.to.file() - 4) == 2;
    if (castling) {
        const bool king_side = move.to.file() == 6;
        const std::string side = king_side ? "king side" : "queen side";
        const SideRights rights = position_.castling().of(us);
        const int rook_file = king_side ? 7 : 0;
        if (!(king_side ? rights.king_side : rights.queen_side) ||
            position_.at(square_at(rook_file, home)) != Piece{us, Kind::rook}) {
            return refuse(Refusal::castle_rights_lost,
                          what + to_string(us) + " can no longer castle on the " + side +
                              ": the king or that rook has moved, or the rook was captured");
        }
        // The files strictly between the king (file 4) and the rook.
        for (int file = std::min(4, rook_file) + 1; file < std::max(4, rook_file); ++file) {
            if (position_.at(square_at(file, home))) {
                return refuse(Refusal::castle_path_blocked,
                              what + "cannot castle: " + to_string(square_at(file, home)) +
                                  " is between the king and the rook and is not empty");
            }
        }
        if (position_.in_check(us)) {
            return refuse(Refusal::castle_out_of_check, what + "cannot castle while in check");
        }
        const Square crossed = square_at(king_side ? 5 : 3, home);
        if (position_.attacked(crossed, opposite(us))) {
            return refuse(Refusal::castle_through_check,
                          what + "cannot castle: the king would cross " + to_string(crossed) +
                              ", which is attacked");
        }
    }

    // Is there a pseudo-legal move from this square to that one? The
    // promotion letter is ignored here so that a missing or wrong letter
    // gets its own reason below.
    const std::vector<Move> candidates = position_.pseudo_legal_moves();
    const bool reachable = std::any_of(candidates.begin(), candidates.end(), [&](const Move& m) {
        return m.from == move.from && m.to == move.to;
    });
    if (!reachable) {
        return refuse(Refusal::illegal_for_piece, what + "a " + to_string(piece->kind) +
                                                      " cannot move from " + to_string(move.from) +
                                                      " to " + to_string(move.to) + " here");
    }
    const bool promoting = piece->kind == Kind::pawn && move.to.rank() == 7 - home;
    if (promoting && !move.promotion) {
        return refuse(Refusal::promotion_required,
                      what + "a pawn reaching the last rank must become a queen, rook, bishop, or "
                             "knight: add q, r, b, or n");
    }
    if (!promoting && move.promotion) {
        return refuse(Refusal::promotion_not_allowed,
                      what + "only a pawn reaching the last rank can promote");
    }
    if (promoting && (*move.promotion == Kind::king || *move.promotion == Kind::pawn)) {
        return refuse(Refusal::promotion_not_allowed,
                      what + "a pawn may become a queen, rook, bishop, or knight");
    }
    if (!position_.is_legal(move)) {
        return refuse(Refusal::leaves_king_in_check,
                      castling ? what + "cannot castle: the king would land on " +
                                     to_string(move.to) + ", which is attacked"
                               : what + "that would leave " + to_string(us) + "'s king in check");
    }
    return Verdict{};
}
// [/snippet:check]

// [snippet:play]
Verdict Game::play(const Move& move) {
    Verdict verdict = check(move);
    if (!verdict.accepted()) return verdict;  // refused: nothing has changed
    apply(move);
    redo_.clear();  // a new move starts a new line: the old one cannot be redone
    verdict.text = "played " + to_string(move);
    if (state_ != GameState::in_progress) verdict.text += std::string(": ") + to_string(state_);
    return verdict;
}

Verdict Game::play(std::string_view coordinates) {
    const std::optional<Move> move = parse_move(coordinates);
    if (!move) {
        return refuse(Refusal::bad_notation,
                      "\"" + std::string(coordinates) +
                          "\" is not coordinate notation: give two squares such as e2e4, and q, "
                          "r, b, or n for a promotion (e7e8q)");
    }
    return play(*move);
}

void Game::apply(const Move& move) {
    history_.push_back(position_.make(move));
    update_state();
}
// [/snippet:play]

// [snippet:undo]
// Undo unmakes the last record and keeps its move for redo. Redo plays
// that move again without checking it: the position is exactly the one in
// which it was legal, because unmake restored everything.
Verdict Game::undo() {
    if (history_.empty()) return refuse(Refusal::nothing_to_undo, "no move to take back");
    const MoveRecord record = history_.back();
    history_.pop_back();
    position_.unmake(record);
    redo_.push_back(record.move);
    update_state();  // undoing a mate reopens the game
    return Verdict{Refusal::none, "took back " + to_string(record.move)};
}

Verdict Game::redo() {
    if (redo_.empty()) return refuse(Refusal::nothing_to_redo, "no move to play again");
    const Move move = redo_.back();
    redo_.pop_back();
    apply(move);
    return Verdict{Refusal::none, "played again " + to_string(move)};
}
// [/snippet:undo]

// [snippet:update-state]
// Run after every change. No legal move means the game is over: checkmate
// if the side to move is in check, stalemate if not. Checkmate wins even on
// the hundredth half-move, so the fifty-move rule is looked at last.
void Game::update_state() {
    const Color us = position_.to_move();
    if (position_.legal_moves().empty()) {
        if (!position_.in_check(us)) {
            state_ = GameState::draw_by_stalemate;
        } else {
            state_ = us == Color::white ? GameState::black_wins : GameState::white_wins;
        }
    } else if (position_.halfmove_clock() >= 100) {
        state_ = GameState::draw_by_fifty_moves;  // 100 half-moves: fifty by each side
    } else {
        state_ = GameState::in_progress;
    }
}
// [/snippet:update-state]

const char* to_string(GameState state) {
    switch (state) {
        case GameState::in_progress: return "in progress";
        case GameState::white_wins: return "checkmate, White wins";
        case GameState::black_wins: return "checkmate, Black wins";
        case GameState::draw_by_stalemate: return "stalemate, a draw";
        case GameState::draw_by_fifty_moves: return "fifty moves without a capture or pawn move, a draw";
    }
    return "?";  // not reached
}

}  // namespace chess
