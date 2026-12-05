#include "computer.hpp"

#include <algorithm>
#include <cstdlib>

namespace c4 {

// [snippet:centre-first]
std::vector<int> centre_first(int columns) {
    std::vector<int> order;
    for (int column = 0; column < columns; ++column) order.push_back(column);

    // How far a column is from the centre, doubled so that it stays a whole
    // number: on 6 columns the centre is at 2.5, and column 2 is 0.5 away,
    // which doubled is |2 * 2 - 5| = 1.
    // [columns] copies the board width into the lambda, so it can use it.
    auto distance = [columns](int column) { return std::abs(2 * column - (columns - 1)); };

    // Sort by distance. stable_sort keeps columns that are equally near in
    // the order they were in, left to right, so ties go to the left one.
    // The lambda answers "should a come before b?"; [&distance] lets it
    // call the distance lambda above.
    std::stable_sort(order.begin(), order.end(),
                     [&distance](int a, int b) { return distance(a) < distance(b); });
    return order;
}
// [/snippet:centre-first]

// [snippet:choose-column]
std::optional<int> choose_column(const Game& game) {
    if (game.status() != Status::in_progress) return std::nullopt;

    const Player me = game.to_move();
    const Player opponent = other(me);
    const std::vector<int> order = centre_first(game.board().columns());

    // 1. A move that wins now.
    for (const int column : order) {
        if (game.would_win(column, me)) return column;
    }
    // 2. A cell where the opponent would win next move: take it first.
    //    would_win ignores whose turn it is, which is what lets us ask
    //    about the opponent's move here.
    for (const int column : order) {
        if (game.would_win(column, opponent)) return column;
    }
    // 3. Otherwise the playable column nearest the centre. A column in the
    //    middle is part of more possible lines than one at the edge. While
    //    the game is in progress the board is not full, so some column is
    //    always playable and the loop returns.
    for (const int column : order) {
        if (game.check_move(column) == Refusal::none) return column;
    }
    return std::nullopt;  // not reached while the game is in progress
}
// [/snippet:choose-column]

}  // namespace c4
