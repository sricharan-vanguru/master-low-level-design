// CS-13 step 1 demo: refused moves and why, a scholar's mate, undo and
// redo of the mate, and the three special moves.

#include <initializer_list>
#include <iostream>
#include <string_view>

#include "game.hpp"

using namespace chess;

namespace {

// Plays each move in coordinate notation and prints the answer.
void play(Game& game, std::initializer_list<std::string_view> moves) {
    for (std::string_view text : moves) {
        const Verdict verdict = game.play(text);
        std::cout << (verdict.accepted() ? "  ok:      " : "  refused: ") << verdict.text << "\n";
    }
}

}  // namespace

int main() {
    // [snippet:demo]
    Game game;  // the standard start, White to move
    std::cout << "Refused requests:\n";
    play(game, {"e2x4", "e7e5", "e2e5", "g1g3", "e1g1"});

    std::cout << "\nScholar's mate:\n";
    play(game, {"e2e4", "e7e5", "f1c4", "b8c6", "d1h5", "g8f6", "h5f7", "a7a6"});
    std::cout << diagram(game.position());

    std::cout << "\nUndo and redo:\n";
    const Verdict undone = game.undo();  // takes back the mate: the game is open again
    std::cout << "  " << undone.text << " -> " << to_string(game.state()) << "\n";
    const Verdict redone = game.redo();
    std::cout << "  " << redone.text << " -> " << to_string(game.state()) << "\n";
    std::cout << "  " << game.redo().text << "\n";  // refused: nothing left to redo

    std::cout << "\nSpecial moves:\n";
    Game special(Position::from_fen("r3k2r/1P6/8/3pP3/8/8/8/R3K2R w KQkq d6 0 1"));
    play(special, {"e5d6", "e8c8", "e8g8", "b7b8", "b7a8q", "f8a8", "e1g1"});
    std::cout << "  " << special.position().to_fen() << "\n";
    while (special.undo().accepted()) {
    }  // undo everything, back to the position the game started from
    std::cout << "  after undoing all: " << special.position().to_fen() << "\n";
    // [/snippet:demo]
}
