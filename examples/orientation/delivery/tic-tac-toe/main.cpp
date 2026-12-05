// One game of tic-tac-toe, including four refused moves.
#include <iostream>
#include <string>

#include "game.hpp"

using namespace tic_tac_toe;

// namespace { ... } with no name keeps these helpers private to this file.
namespace {

// The character to print for a mark.
char symbol(Mark mark) { return mark == Mark::x ? 'X' : 'O'; }

// Text for each result. The switch has a case for every value, so the
// final return is never reached; it is there because the compiler cannot
// be sure an enum holds only its listed values, and a function returning
// a string must return something on every path.

std::string describe(MoveResult result) {
    switch (result) {
        case MoveResult::accepted: return "accepted";
        case MoveResult::game_over: return "refused: the game is over";
        case MoveResult::not_your_turn: return "refused: not your turn";
        case MoveResult::out_of_bounds: return "refused: outside the board";
        case MoveResult::cell_taken: return "refused: cell already taken";
    }
    return "unknown";
}

// Text for each game state; the final return is there for the same reason.
std::string describe(GameState state) {
    switch (state) {
        case GameState::in_progress: return "in progress";
        case GameState::x_won: return "X won";
        case GameState::o_won: return "O won";
        case GameState::draw: return "draw";
    }
    return "unknown";
}

// Prints the board as three lines, such as "O . X".
void print(const Board& board) {
    for (int row = 0; row < Board::size; ++row) {
        for (int col = 0; col < Board::size; ++col) {
            // mark is a std::optional<Mark>. `mark ? symbol(*mark) : '.'`
            // prints the mark's symbol if the cell has one (*mark reads it),
            // and a dot if it is empty. After each cell comes a space, or a
            // line break after the last cell of the row.
            const auto mark = board.mark_at(row, col);
            std::cout << (mark ? symbol(*mark) : '.') << (col + 1 < Board::size ? " " : "\n");
        }
    }
}

}  // namespace

int main() {
    // [snippet:usage]
    // One move: who plays, and where. A struct declared inside main is
    // fine for a type only main uses. moves[] is a plain array of them,
    // listed with braces; it is the game traced on the design workflow page.
    struct Move {
        Mark player;
        int row;
        int col;
    };
    const Move moves[] = {{Mark::x, 1, 1}, {Mark::x, 0, 0}, {Mark::o, 1, 1}, {Mark::o, 0, 0},
                          {Mark::x, 3, 0}, {Mark::x, 0, 2}, {Mark::o, 0, 1}, {Mark::x, 2, 0},
                          {Mark::o, 2, 2}};

    // Play every move, and print what play said about each one.
    Game game;
    for (const Move& move : moves) {
        const MoveResult result = game.play(move.player, move.row, move.col);
        std::cout << symbol(move.player) << " at (" << move.row << ", " << move.col
                  << "): " << describe(result) << '\n';
    }
    print(game.board());
    std::cout << "result: " << describe(game.state()) << '\n';
    // [/snippet:usage]
}
