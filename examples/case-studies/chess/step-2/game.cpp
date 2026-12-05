#include "game.hpp"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace chess {

namespace {

Verdict refuse(Refusal why, std::string text) { return Verdict{why, std::move(text)}; }

// [snippet:could-mate]
// Whether `side` could ever give mate, judged by material alone. A bare
// king never can, and a king with one bishop or one knight cannot against
// a bare king. Anything else counts as able to mate: with a single minor
// piece against other material a mate can usually be built with the
// help of the opponent's own pieces.
// This is a simplification of the FIDE rule ("cannot checkmate by any
// possible series of legal moves"): it ignores the position, so it calls
// a win where only bishops on squares of one colour are left, or where
// pawns are locked so that nothing can get through.
bool could_mate(const Position& position, Color side) {
    int minor_pieces = 0;          // side's knights and bishops
    bool other_material = false;   // side's pawns, rooks, or queens
    bool opponent_material = false;  // anything the opponent has besides the king
    for (int index = 0; index < 64; ++index) {
        const std::optional<Piece> piece = position.at(Square{index});
        if (!piece || piece->kind == Kind::king) continue;
        if (piece->color != side) {
            opponent_material = true;
        } else if (piece->kind == Kind::knight || piece->kind == Kind::bishop) {
            ++minor_pieces;
        } else {
            other_material = true;
        }
    }
    if (other_material) return true;
    if (minor_pieces == 0) return false;                       // a bare king
    if (minor_pieces == 1 && !opponent_material) return false;  // K+B or K+N against a bare king
    return true;
}
// [/snippet:could-mate]

}  // namespace

Game::Game() : Game(Position::start()) {}

Game::Game(Position start) : start_(start), position_(start) { update_state(); }

Game::Game(TimeControl control, const Clock& clock) : Game(Position::start(), control, clock) {}

// The ChessClock constructor throws for a bad time control, so no Game is
// ever made with one.
Game::Game(Position start, TimeControl control, const Clock& clock)
    : start_(start),
      position_(start),
      time_source_(&clock),
      clock_(ChessClock(control, position_.to_move(), clock.now())) {
    update_state();  // also stops the clock if the start position is already over
}

std::optional<TimeControl> Game::time_control() const {
    if (!clock_) return std::nullopt;
    return clock_->control();
}

std::optional<std::chrono::milliseconds> Game::remaining(Color color) const {
    if (!clock_) return std::nullopt;
    return clock_->remaining(color, time_source_->now());
}

bool Game::flag_fell_now() const {
    return state_ == GameState::in_progress && clock_ && clock_->flag_fell(time_source_->now());
}

// [snippet:check-flag]
GameState Game::check_flag() {
    if (!flag_fell_now()) return state_;
    const Color flagged = *clock_->running();  // only a running clock can fall
    clock_->stop(time_source_->now());
    const Color opponent = opposite(flagged);
    if (!could_mate(position_, opponent)) {
        state_ = GameState::draw_on_time;
    } else {
        state_ = opponent == Color::white ? GameState::white_wins_on_time
                                          : GameState::black_wins_on_time;
    }
    return state_;
}
// [/snippet:check-flag]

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
    if (flag_fell_now()) {
        // play() would end the game first; check() is const, so it only says so.
        return refuse(Refusal::game_over,
                      what + to_string(position_.to_move()) + "'s time has run out");
    }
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
    check_flag();  // a flag that fell before this request ends the game first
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
    if (clock_) clock_->press(time_source_->now());  // charge the mover, add the increment
    update_state();
}
// [/snippet:play]

// [snippet:undo]
// Undo unmakes the last record and keeps its move for redo. Redo plays
// that move again without checking it: the position is exactly the one in
// which it was legal, because unmake restored everything.
//
// With clocks (step 2) the policy is:
// - a result on time is final: the time really ran out, so it cannot be
//   taken back;
// - undo removes the increment the undone move earned and restarts the
//   mover's clock, but gives back no thinking time to either side;
// - redo is like playing the move again now: the mover is charged for the
//   time since the undo and earns the increment again.
Verdict Game::undo() {
    if (ended_on_time(check_flag())) {
        return refuse(Refusal::result_on_time_is_final,
                      "the game was decided on time, which cannot be taken back");
    }
    if (history_.empty()) return refuse(Refusal::nothing_to_undo, "no move to take back");
    const MoveRecord record = history_.back();
    history_.pop_back();
    position_.unmake(record);
    redo_.push_back(record.move);
    if (clock_) clock_->take_back(record.moved.color, time_source_->now());
    update_state();  // undoing a mate reopens the game
    return Verdict{Refusal::none, "took back " + to_string(record.move)};
}

Verdict Game::redo() {
    if (check_flag() != GameState::in_progress) {
        return refuse(Refusal::game_over, std::string("the game is over (") + to_string(state_) + ")");
    }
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
// the hundredth half-move, so the fifty-move rule is looked at last. The
// results on time are set only by check_flag. A game that has ended stops
// its clock.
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
    if (clock_ && state_ != GameState::in_progress) clock_->stop(time_source_->now());
}
// [/snippet:update-state]

const char* to_string(GameState state) {
    switch (state) {
        case GameState::in_progress: return "in progress";
        case GameState::white_wins: return "checkmate, White wins";
        case GameState::black_wins: return "checkmate, Black wins";
        case GameState::draw_by_stalemate: return "stalemate, a draw";
        case GameState::draw_by_fifty_moves: return "fifty moves without a capture or pawn move, a draw";
        case GameState::white_wins_on_time: return "Black's time ran out, White wins";
        case GameState::black_wins_on_time: return "White's time ran out, Black wins";
        case GameState::draw_on_time: return "time ran out, but the other side cannot mate: a draw";
    }
    return "?";  // not reached
}

bool ended_on_time(GameState state) {
    return state == GameState::white_wins_on_time || state == GameState::black_wins_on_time ||
           state == GameState::draw_on_time;
}

}  // namespace chess
