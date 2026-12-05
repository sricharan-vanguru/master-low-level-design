// CS-13 step 2 demo: a timed game with an increment, an undo under the
// clock policy, the game as PGN, and a loss on time.

#include <chrono>
#include <iostream>
#include <string>
#include <string_view>

#include "clock.hpp"
#include "game.hpp"
#include "pgn.hpp"

using namespace chess;
using namespace std::chrono_literals;

namespace {

// 175 400 ms as "2:55.4": minutes, seconds, tenths.
std::string format(std::chrono::milliseconds time) {
    const auto total = time.count();
    const auto seconds = total / 1000 % 60;
    return std::to_string(total / 60'000) + ":" + (seconds < 10 ? "0" : "") +
           std::to_string(seconds) + "." + std::to_string(total / 100 % 10);
}

void show_clocks(const Game& game) {
    std::cout << " White " << format(*game.remaining(Color::white)) << ", Black "
              << format(*game.remaining(Color::black)) << "\n";
}

// Lets `think` pass on the clock, then plays the move and prints it in SAN.
void play(Game& game, ManualClock& clock, std::string_view coordinates,
          std::chrono::milliseconds think) {
    clock.advance(think);
    // SAN is worked out before the move is made, and only for a move that
    // will be accepted (to_san requires a legal move).
    const std::optional<Move> move = parse_move(coordinates);
    const bool accepted = move && game.check(*move).accepted();
    const std::string san = accepted ? to_san(game.position(), *move) : "";
    const Verdict verdict = game.play(coordinates);
    std::cout << (verdict.accepted() ? san : "refused: " + verdict.text) << " after "
              << std::chrono::duration_cast<std::chrono::seconds>(think).count() << " s:";
    show_clocks(game);
}

}  // namespace

int main() {
    // [snippet:demo]
    // The clock is declared before the game, because the game keeps a
    // pointer to it and must not outlive it.
    ManualClock clock;
    Game game(TimeControl{180s, 2s}, clock);  // 3 minutes, plus 2 seconds a move
    std::cout << "Start:";
    show_clocks(game);
    play(game, clock, "e2e4", 5s);
    play(game, clock, "e7e5", 3s);
    play(game, clock, "g1f3", 12s);
    play(game, clock, "b8c6", 4s);
    play(game, clock, "f1b5", 20s);
    play(game, clock, "a7a6", 7s);

    std::cout << "\nUndo after 2 s, redo after 1 s more:\n";
    clock.advance(2s);
    std::cout << "  " << game.undo().text << ":";
    show_clocks(game);  // White used 2 s; Black keeps its 7 s used and loses its 2 s increment
    clock.advance(1s);
    std::cout << "  " << game.redo().text << ":";
    show_clocks(game);

    PgnTags tags;
    tags.event = "CS-13 demo";
    tags.date = "2026.11.28";
    tags.white = "Ann";
    tags.black = "Ben";
    std::cout << "\n" << to_pgn(game, tags);

    std::cout << "\nWhite thinks for 3 minutes:\n";
    clock.advance(180s);
    std::cout << "  " << to_string(game.check_flag()) << "\n";
    std::cout << "  " << game.play("b5c6").text << "\n";
    std::cout << "  " << game.undo().text << "\n";
    std::cout << "\n" << to_pgn(game, tags);
    // [/snippet:demo]
}
