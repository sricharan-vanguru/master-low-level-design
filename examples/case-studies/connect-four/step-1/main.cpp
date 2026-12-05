// CS-15 step 1 demo: a short scripted game. It shows two refused moves
// (a full column and a column off the board), a win completed in the middle
// of a line, and a move refused after the game is over.

#include <iostream>

#include "game.hpp"

using namespace c4;

namespace {

// Plays one move and prints what happened.
void play(Game& game, int column) {
    const MoveResult result = game.play(column);
    if (result.accepted()) {
        std::cout << result.message << "\n";
    } else {
        std::cout << "Refused (" << to_string(result.refusal) << "): " << result.message << "\n";
    }
}

}  // namespace

// [snippet:demo]
int main() {
    Game game;
    // Six discs fill column 0, alternating red and yellow, so no line.
    for (int i = 0; i < 6; ++i) play(game, 0);
    std::cout << "\n" << to_text(game.board()) << "\n";

    play(game, 0);  // refused: column 0 is full; still red's turn
    play(game, 7);  // refused: there is no column 7
    // Red builds 3, 4 and 6 on the bottom row; yellow stacks on top of them.
    for (const int column : {3, 3, 4, 4, 6, 6}) play(game, column);
    play(game, 5);  // red fills the gap at 5: four across, columns 3 to 6
    play(game, 1);  // refused: the game is over

    std::cout << "\n" << to_text(game.board()) << "\n";
    std::cout << "Status: " << to_string(game.status()) << "\n";
    return 0;
}
// [/snippet:demo]
