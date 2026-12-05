// CS-15 step 2 demo: rules refused at construction, then a game on a 6 by 5
// board, four to win. Red's moves are scripted; yellow is the computer. It
// shows the computer blocking, red winning with two threats at once (which
// a rule that looks one move ahead cannot stop), and undo reopening the
// finished game.

#include <iostream>
#include <optional>
#include <stdexcept>

#include "computer.hpp"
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

// The computer picks a column for whoever is to move, and plays it.
void computer_move(Game& game) {
    const std::optional<int> column = choose_column(game);
    if (!column) return;  // the game is over: nothing to play
    std::cout << "Computer chooses column " << *column << ". ";
    play(game, *column);
}

}  // namespace

// [snippet:demo]
int main() {
    // Rules are checked when the game is made: a line of 6 cannot fit up a
    // board 5 rows high.
    try {
        const Game impossible{Rules{6, 5, 6}};
    } catch (const std::invalid_argument& error) {
        std::cout << "Rules{6, 5, 6} refused: " << error.what() << "\n\n";
    }

    Game game{Rules{6, 5, 4}};
    // Red's moves; after each one the computer answers for yellow. After
    // red's win, computer_move finds no move and prints nothing.
    for (const int column : {2, 3, 4, 5}) {
        play(game, column);
        computer_move(game);
    }
    std::cout << "\n" << to_text(game.board()) << "\n";
    std::cout << "Status: " << to_string(game.status()) << "\n\n";

    // Undo red's winning move: the disc comes off and the game reopens.
    if (game.undo()) std::cout << "Undo: the last move is taken back.\n";
    std::cout << "Status: " << to_string(game.status()) << ", " << to_string(game.to_move())
              << " to move, " << game.history().size() << " moves in the history\n";
    std::cout << "\n" << to_text(game.board()) << "\n";

    // Now the computer plays red's move: it finds the win at once.
    computer_move(game);
    std::cout << "Status: " << to_string(game.status()) << "\n";
    return 0;
}
// [/snippet:demo]
