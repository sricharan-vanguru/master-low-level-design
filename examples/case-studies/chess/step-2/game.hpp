#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "chess_clock.hpp"
#include "clock.hpp"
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
//
// Step 2 adds the three ways a game can end on the clock. A side whose
// time runs out loses, unless the opponent could not possibly mate, in
// which case it is a draw (see could_mate in game.cpp for how that is
// simplified). Every switch over GameState must now handle them; the
// compiler's -Wswitch warning points at each one.
enum class GameState {
    in_progress,
    white_wins,
    black_wins,
    draw_by_stalemate,
    draw_by_fifty_moves,
    white_wins_on_time,  // Black's flag fell
    black_wins_on_time,  // White's flag fell
    draw_on_time,        // a flag fell, but the other side had no mating material
};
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
    result_on_time_is_final,  // undo after a flag fall: the time really ran out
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
//
// Step 2: a game may be timed. It then owns a ChessClock (a value) and
// reads the time from a Clock it does not own: the caller creates that
// Clock first and keeps it alive for as long as the Game. The first
// side's clock starts when the Game is created.
class Game {
public:
    // An untimed game from the standard start.
    Game();
    // An untimed game from any position (a puzzle, a test, an adjourned game).
    explicit Game(Position start);
    // Timed games. Throws std::invalid_argument for a base time that is not
    // positive or a negative increment.
    Game(TimeControl control, const Clock& clock);
    Game(Position start, TimeControl control, const Clock& clock);

    // The position the game began from, for replaying the history (PGN).
    [[nodiscard]] const Position& start_position() const { return start_; }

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

    // Takes back the last move (allowed after checkmate, stalemate, or the
    // fifty-move draw, which reopens the game). Refused when no move has
    // been made, and once the game has been decided on time.
    Verdict undo();
    // Plays again the move undo took back most recently. Refused when
    // nothing has been undone since the last new move, and once a flag
    // has fallen.
    Verdict redo();

    // The time control, or empty for an untimed game.
    [[nodiscard]] std::optional<TimeControl> time_control() const;
    // Time left for `color` now, or empty for an untimed game.
    [[nodiscard]] std::optional<std::chrono::milliseconds> remaining(Color color) const;
    // Ends the game if the running side's time has run out, and returns
    // the state. Moves, undo, and redo call it first, so a flag that fell
    // while nobody was looking is noticed at the next request; a display
    // may also call it whenever it likes.
    GameState check_flag();

private:
    void apply(const Move& move);  // make it, record it, press the clock, update the state
    void update_state();
    [[nodiscard]] bool flag_fell_now() const;

    Position start_;
    Position position_;
    std::vector<MoveRecord> history_;
    std::vector<Move> redo_;  // the last one is redone first
    GameState state_ = GameState::in_progress;
    const Clock* time_source_ = nullptr;  // not owned; null for an untimed game
    std::optional<ChessClock> clock_;     // empty for an untimed game
};
// [/snippet:game]

[[nodiscard]] const char* to_string(GameState state);
// True for the three results decided by a flag fall.
[[nodiscard]] bool ended_on_time(GameState state);

}  // namespace chess
