#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "move.hpp"
#include "position.hpp"

namespace chess {

// [snippet:game-state]
// Where the game stands. Checkmate is a win for the side that gave it;
// stalemate (no legal move, not in check) is a draw. The fifty-move rule
// is applied automatically here, as soon as fifty moves by each side pass
// with no capture and no pawn move; under FIDE rules a player must claim
// it (and only the seventy-five-move rule is automatic). Left out on
// purpose: threefold repetition, draws by insufficient material, draws by
// agreement, and resignation.
enum class GameState { in_progress, white_wins, black_wins, draw_by_stalemate, draw_by_fifty_moves };
// [/snippet:game-state]

// [snippet:refusal]
// Why a request was refused. The enum is for code (tests, a UI choosing a
// message); the text in Verdict is for people.
enum class Refusal {
    none,                   // accepted
    bad_notation,           // not coordinate notation such as e2e4 or e7e8q
    game_over,              // the game has ended: undo is still allowed
    empty_square,           // nothing stands on the from-square
    not_your_piece,         // the piece belongs to the side not to move
    illegal_for_piece,      // that piece cannot move that way from there
    promotion_required,     // a pawn reaching the last rank must name a piece
    promotion_not_allowed,  // a letter given for a move that is not a promotion
    castle_rights_lost,     // the king or that rook has moved, or the rook is gone
    castle_path_blocked,    // a square between the king and the rook is occupied
    castle_out_of_check,    // the king is in check
    castle_through_check,   // the square the king crosses is attacked
    leaves_king_in_check,   // the mover's king would be attacked afterwards
    nothing_to_undo,
    nothing_to_redo,
};

// The answer to every request that may be refused: accepted, or refused
// with a reason and an explanation.
struct Verdict {
    Refusal refusal = Refusal::none;
    std::string text;

    [[nodiscard]] bool accepted() const { return refusal == Refusal::none; }
};
// [/snippet:refusal]

// [snippet:game]
// One game: the position, the moves made (for undo), the moves undone (for
// redo), and the result. It owns all of these by value; nothing is shared.
//
// Rules live in two places. Position knows how pieces move. Game decides
// whether a request is allowed, says why not, keeps the history, and
// works out the result after every change.
class Game {
public:
    // A game from the standard start.
    Game();
    // A game from any position (a puzzle, a test, an adjourned game).
    explicit Game(Position start);

    [[nodiscard]] const Position& position() const { return position_; }
    [[nodiscard]] GameState state() const { return state_; }
    // The legal moves of the side to move; none once the game is over.
    [[nodiscard]] std::vector<Move> legal_moves() const;
    // The moves made so far, oldest first.
    [[nodiscard]] const std::vector<MoveRecord>& history() const { return history_; }

    // Whether `move` would be accepted now, and if not, why. Changes nothing.
    [[nodiscard]] Verdict check(const Move& move) const;
    // Plays the move if check() accepts it. Playing a move forgets
    // anything that could have been redone.
    Verdict play(const Move& move);
    // The same, from coordinate notation such as "e2e4" or "e7e8q".
    Verdict play(std::string_view coordinates);

    // Takes back the last move (allowed after the game has ended, which
    // reopens it). Refused when no move has been made.
    Verdict undo();
    // Plays again the move undo took back most recently. Refused when
    // nothing has been undone since the last new move.
    Verdict redo();

private:
    void apply(const Move& move);  // make it, record it, update the state
    void update_state();

    Position position_;
    std::vector<MoveRecord> history_;
    std::vector<Move> redo_;  // the last one is redone first
    GameState state_ = GameState::in_progress;
};
// [/snippet:game]

[[nodiscard]] const char* to_string(GameState state);

}  // namespace chess
