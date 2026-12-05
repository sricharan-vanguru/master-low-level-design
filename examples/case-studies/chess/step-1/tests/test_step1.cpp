// Step 1: board, legal moves, refusals, game end, undo and redo. Tests
// are named after the acceptance criteria on the CS-13 page.

#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "game.hpp"
#include "lld_test.hpp"

using namespace chess;

namespace chess {
std::ostream& operator<<(std::ostream& out, GameState state) { return out << to_string(state); }
std::ostream& operator<<(std::ostream& out, Refusal refusal) {
    return out << "Refusal(" << static_cast<int>(refusal) << ")";
}
}  // namespace chess

namespace {

Game from_fen(std::string_view fen) { return Game(Position::from_fen(fen)); }

Move move(std::string_view text) { return parse_move(text).value(); }

// Plays every move, checking each is accepted, and returns the verdict of the last.
Verdict play_all(Game& game, std::initializer_list<std::string_view> moves) {
    Verdict last;
    for (std::string_view text : moves) {
        last = game.play(text);
        if (!last.accepted()) {
            std::cerr << "  refused " << text << ": " << last.text << '\n';
            LLD_CHECK(last.accepted());
        }
    }
    return last;
}

std::string fen_after(std::string_view fen, std::string_view coordinates) {
    Game game = from_fen(fen);
    const Verdict verdict = game.play(coordinates);
    LLD_CHECK(verdict.accepted());
    return game.position().to_fen();
}

// Castling, en passant, and promotion: rare in random play, so the random
// game test favours them to make sure undo is tried on each.
bool special(const Position& position, const Move& m) {
    const Kind kind = position.at(m.from)->kind;
    const bool castle = kind == Kind::king && std::abs(m.to.file() - m.from.file()) == 2;
    const bool en_passant = kind == Kind::pawn && position.en_passant() == m.to;
    return m.promotion.has_value() || castle || en_passant;
}

std::uint64_t perft_of(std::string_view fen, int depth) {
    Position position = Position::from_fen(fen);
    const Position before = position;
    const std::uint64_t leaves = perft(position, depth);
    LLD_CHECK(position == before);  // perft leaves the position as it found it
    return leaves;
}

const std::string_view start_fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::string_view castling_fen = "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1";

}  // namespace

// ---- AC 1: board and notation ------------------------------------------------

LLD_TEST(ac_1_1_the_start_position_has_every_piece_at_home) {
    const Position start = Position::start();
    LLD_CHECK_EQ(start.to_fen(), std::string(start_fen));
    LLD_CHECK(start.at(*parse_square("e1")) == (Piece{Color::white, Kind::king}));
    LLD_CHECK(start.at(*parse_square("d8")) == (Piece{Color::black, Kind::queen}));
    LLD_CHECK(!start.at(*parse_square("e4")));
    LLD_CHECK(start.to_move() == Color::white);
    LLD_CHECK_EQ(diagram(start).substr(0, 18), std::string("8 r n b q k b n r\n"));
}

LLD_TEST(ac_1_2_fen_round_trips_and_bad_fen_is_refused) {
    for (std::string_view fen :
         {start_fen, castling_fen,
          std::string_view("rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3"),
          std::string_view("8/8/8/4k3/8/8/8/R3K3 b - - 99 60")}) {
        LLD_CHECK_EQ(Position::from_fen(fen).to_fen(), std::string(fen));
    }
    // The clocks may be left out; they default to 0 and 1.
    LLD_CHECK_EQ(Position::from_fen("4k3/8/8/8/8/8/8/4K3 w - -").to_fen(),
                 std::string("4k3/8/8/8/8/8/8/4K3 w - - 0 1"));
    for (std::string_view bad : {
             "",                                                          // nothing
             "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq",        // too few fields
             "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBN w KQkq - 0 1",   // rank of 7
             "rnbqkbnr/pppppppp/9/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",  // rank of 9
             "rnbqkbnr/pppppppp/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",    // 7 ranks
             "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNX w KQkq - 0 1",  // unknown letter
             "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR x KQkq - 0 1",  // side
             "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkx - 0 1",  // rights
             "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w  - 0 1",      // rights left empty
             "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq e3 0 1", // no pawn passed e3
             "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - -1 1", // counter
             "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 0",  // move 0
             "8/8/8/8/8/8/8/4K3 w - - 0 1",                               // no black king
             "4k3/8/8/8/8/8/8/3KK3 w - - 0 1",                            // two white kings
             "P3k3/8/8/8/8/8/8/4K3 w - - 0 1",                            // pawn on rank 8
             "4k3/8/8/8/8/8/8/4K3 w K - 0 1",                             // right, no rook
             "4k3/4R3/8/8/8/8/8/4K3 w - - 0 1",                           // Black, not to move, in check
         }) {
        LLD_CHECK_THROWS(Position::from_fen(bad), std::invalid_argument);
    }
}

LLD_TEST(ac_1_3_coordinate_notation_is_parsed_and_bad_input_refused) {
    const std::optional<Move> e2e4 = parse_move("e2e4");
    LLD_CHECK(e2e4.has_value());
    LLD_CHECK(e2e4 == (Move{*parse_square("e2"), *parse_square("e4"), std::nullopt}));
    LLD_CHECK(parse_move("e7e8q")->promotion == Kind::queen);
    LLD_CHECK(parse_move("a2a1n")->promotion == Kind::knight);
    LLD_CHECK_EQ(to_string(*parse_move("e7e8r")), std::string("e7e8r"));
    for (std::string_view bad : {"", "e2", "e2e", "e2e44", "i2e4", "e0e4", "e2e9", "E2E4", "e2e4k",
                                 "e2e4p", "e2e4Q", "e2-e4", " e2e4", "e2e4 "}) {
        LLD_CHECK(!parse_move(bad).has_value());
    }
    Game game;
    const Verdict verdict = game.play("e2x4");
    LLD_CHECK_EQ(verdict.refusal, Refusal::bad_notation);
    LLD_CHECK(verdict.text.find("e2x4") != std::string::npos);
    LLD_CHECK_EQ(game.position().to_fen(), std::string(start_fen));
}

// ---- AC 2: move generation, including every special move --------------------
// Perft counts are the published values from the Chess Programming Wiki's
// "Perft Results" page (start position, "Kiwipete", positions 3, 4 and 5).

// [snippet:perft-tests]
LLD_TEST(ac_2_1_perft_from_the_start_matches_published_counts) {
    LLD_CHECK_EQ(perft_of(start_fen, 1), std::uint64_t{20});
    LLD_CHECK_EQ(perft_of(start_fen, 2), std::uint64_t{400});
    LLD_CHECK_EQ(perft_of(start_fen, 3), std::uint64_t{8902});
    LLD_CHECK_EQ(perft_of(start_fen, 4), std::uint64_t{197281});
}

LLD_TEST(ac_2_2_perft_kiwipete_matches_published_counts) {
    // Castling both ways for both sides, pins, en passant, and promotions.
    const std::string_view kiwipete =
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";
    LLD_CHECK_EQ(perft_of(kiwipete, 1), std::uint64_t{48});
    LLD_CHECK_EQ(perft_of(kiwipete, 2), std::uint64_t{2039});
    LLD_CHECK_EQ(perft_of(kiwipete, 3), std::uint64_t{97862});
}

LLD_TEST(ac_2_3_perft_endgame_with_en_passant_pins_matches_published_counts) {
    const std::string_view position3 = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1";
    LLD_CHECK_EQ(perft_of(position3, 1), std::uint64_t{14});
    LLD_CHECK_EQ(perft_of(position3, 2), std::uint64_t{191});
    LLD_CHECK_EQ(perft_of(position3, 3), std::uint64_t{2812});
    LLD_CHECK_EQ(perft_of(position3, 4), std::uint64_t{43238});
}

LLD_TEST(ac_2_4_perft_promotion_heavy_positions_match_published_counts) {
    const std::string_view position4 =
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1";
    LLD_CHECK_EQ(perft_of(position4, 1), std::uint64_t{6});
    LLD_CHECK_EQ(perft_of(position4, 2), std::uint64_t{264});
    LLD_CHECK_EQ(perft_of(position4, 3), std::uint64_t{9467});
    const std::string_view position5 = "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8";
    LLD_CHECK_EQ(perft_of(position5, 1), std::uint64_t{44});
    LLD_CHECK_EQ(perft_of(position5, 2), std::uint64_t{1486});
    LLD_CHECK_EQ(perft_of(position5, 3), std::uint64_t{62379});
}
// [/snippet:perft-tests]

LLD_TEST(ac_2_5_castling_moves_the_king_and_the_rook_on_both_sides) {
    LLD_CHECK_EQ(fen_after(castling_fen, "e1g1"), std::string("r3k2r/8/8/8/8/8/8/R4RK1 b kq - 1 1"));
    LLD_CHECK_EQ(fen_after(castling_fen, "e1c1"), std::string("r3k2r/8/8/8/8/8/8/2KR3R b kq - 1 1"));
    const std::string_view black_to_move = "r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1";
    LLD_CHECK_EQ(fen_after(black_to_move, "e8g8"), std::string("r4rk1/8/8/8/8/8/8/R3K2R w KQ - 1 2"));
    LLD_CHECK_EQ(fen_after(black_to_move, "e8c8"), std::string("2kr3r/8/8/8/8/8/8/R3K2R w KQ - 1 2"));
}

LLD_TEST(ac_2_6_castling_is_refused_once_the_king_or_that_rook_has_moved) {
    Game king_moved = from_fen(castling_fen);
    play_all(king_moved, {"e1f1", "e8f8", "f1e1", "f8e8"});  // back home, rights gone
    LLD_CHECK_EQ(king_moved.play("e1g1").refusal, Refusal::castle_rights_lost);
    LLD_CHECK_EQ(king_moved.play("e1c1").refusal, Refusal::castle_rights_lost);

    Game rook_moved = from_fen(castling_fen);
    play_all(rook_moved, {"h1h2", "a8a7", "h2h1", "a7a8"});
    LLD_CHECK_EQ(rook_moved.play("e1g1").refusal, Refusal::castle_rights_lost);
    LLD_CHECK(rook_moved.play("e1c1").accepted());  // the other rook never moved
    LLD_CHECK_EQ(rook_moved.play("e8c8").refusal, Refusal::castle_rights_lost);
    LLD_CHECK(rook_moved.play("e8g8").accepted());

    // A captured rook also ends the right, even if a rook later stands there.
    Game rook_taken = from_fen("r3k2r/8/8/8/8/8/6b1/R3K2R b KQkq - 0 1");
    play_all(rook_taken, {"g2h1"});
    LLD_CHECK_EQ(rook_taken.position().to_fen(), std::string("r3k2r/8/8/8/8/8/8/R3K2b w Qkq - 0 2"));
    LLD_CHECK_EQ(rook_taken.play("e1g1").refusal, Refusal::castle_rights_lost);
    // The other rook takes back on h1: a rook is in the corner and f1 and
    // g1 are empty, but the right is still gone.
    Game retaken = from_fen("4k3/8/8/8/8/8/6bR/4K2R b K - 0 1");
    play_all(retaken, {"g2h1", "h2h1", "e8d8"});
    LLD_CHECK_EQ(retaken.position().to_fen(), std::string("3k4/8/8/8/8/8/8/4K2R w - - 1 3"));
    LLD_CHECK_EQ(retaken.play("e1g1").refusal, Refusal::castle_rights_lost);
}

LLD_TEST(ac_2_7_castling_is_refused_when_a_square_between_is_occupied) {
    Game game = from_fen("r3k2r/8/8/8/8/8/8/RN2K1NR w KQkq - 0 1");
    const Verdict king_side = game.play("e1g1");
    LLD_CHECK_EQ(king_side.refusal, Refusal::castle_path_blocked);
    LLD_CHECK(king_side.text.find("g1") != std::string::npos);
    // b1 is not crossed by the king, but it must still be empty.
    LLD_CHECK_EQ(game.play("e1c1").refusal, Refusal::castle_path_blocked);
}

// [snippet:castling-tests]
LLD_TEST(ac_2_8_castling_is_refused_out_of_through_or_into_check) {
    Game in_check = from_fen("r3k2r/8/8/8/8/8/4r3/R3K2R w KQkq - 0 1");
    LLD_CHECK_EQ(in_check.play("e1g1").refusal, Refusal::castle_out_of_check);
    LLD_CHECK_EQ(in_check.play("e1c1").refusal, Refusal::castle_out_of_check);

    Game through = from_fen("4kr2/8/8/8/8/8/8/R3K2R w KQ - 0 1");  // f1 is attacked
    LLD_CHECK_EQ(through.play("e1g1").refusal, Refusal::castle_through_check);
    LLD_CHECK(through.play("e1c1").accepted());

    Game into = from_fen("4k1r1/8/8/8/8/8/8/R3K2R w KQ - 0 1");  // g1 is attacked
    const Verdict verdict = into.play("e1g1");
    LLD_CHECK_EQ(verdict.refusal, Refusal::leaves_king_in_check);
    LLD_CHECK(verdict.text.find("land on g1") != std::string::npos);

    // On the queen side only d1 and c1 matter: an attacked b1 is fine.
    Game b_file = from_fen("1r2k3/8/8/8/8/8/8/R3K2R w KQ - 0 1");
    LLD_CHECK(b_file.play("e1c1").accepted());
}
// [/snippet:castling-tests]

LLD_TEST(ac_2_9_en_passant_takes_the_pawn_beside_and_leaves_no_pawn_behind) {
    Game game;
    play_all(game, {"e2e4", "a7a6", "e4e5", "d7d5"});
    LLD_CHECK(game.position().en_passant() == parse_square("d6"));
    play_all(game, {"e5d6"});
    LLD_CHECK_EQ(game.position().to_fen(),
                 std::string("rnbqkbnr/1pp1pppp/p2P4/8/8/8/PPPP1PPP/RNBQKBNR b KQkq - 0 3"));
    LLD_CHECK(game.history().back().kind == MoveKind::en_passant);
    LLD_CHECK(game.history().back().captured_on == *parse_square("d5"));
}

LLD_TEST(ac_2_10_en_passant_is_allowed_only_straight_after_the_double_step) {
    Game game;
    play_all(game, {"e2e4", "a7a6", "e4e5", "d7d5", "h2h3", "h7h6"});
    LLD_CHECK(!game.position().en_passant().has_value());
    LLD_CHECK_EQ(game.play("e5d6").refusal, Refusal::illegal_for_piece);
    // A single step never gives the right.
    Game single;
    play_all(single, {"e2e4", "d7d6", "e4e5", "d6d5"});
    LLD_CHECK(!single.position().en_passant().has_value());
    LLD_CHECK_EQ(single.play("e5d6").refusal, Refusal::illegal_for_piece);
}

LLD_TEST(ac_2_11_en_passant_is_refused_when_it_would_uncover_a_check) {
    // Taking d5 removes both pawns from rank 5, so the rook on h5 would see a5.
    Game game = from_fen("8/8/8/K2pP2r/8/8/8/7k w - d6 0 1");
    LLD_CHECK_EQ(game.play("e5d6").refusal, Refusal::leaves_king_in_check);
}

LLD_TEST(ac_2_12_a_pawn_promotes_to_the_piece_chosen) {
    const std::string_view fen = "1r5k/P7/8/8/8/8/8/K7 w - - 0 1";
    LLD_CHECK_EQ(fen_after(fen, "a7a8q"), std::string("Qr5k/8/8/8/8/8/8/K7 b - - 0 1"));
    LLD_CHECK_EQ(fen_after(fen, "a7a8n"), std::string("Nr5k/8/8/8/8/8/8/K7 b - - 0 1"));
    LLD_CHECK_EQ(fen_after(fen, "a7b8r"), std::string("1R5k/8/8/8/8/8/8/K7 b - - 0 1"));
    LLD_CHECK_EQ(fen_after(fen, "a7b8b"), std::string("1B5k/8/8/8/8/8/8/K7 b - - 0 1"));
    // Black promotes downwards.
    LLD_CHECK_EQ(fen_after("7k/8/8/8/8/8/p7/7K b - - 0 1", "a2a1q"),
                 std::string("7k/8/8/8/8/8/8/q6K w - - 0 2"));
}

LLD_TEST(ac_2_13_promotion_needs_a_letter_and_only_promotions_take_one) {
    Game game = from_fen("1r5k/P7/8/8/8/8/8/K7 w - - 0 1");
    LLD_CHECK_EQ(game.play("a7a8").refusal, Refusal::promotion_required);
    LLD_CHECK_EQ(game.play(Move{*parse_square("a7"), *parse_square("a8"), Kind::king}).refusal,
                 Refusal::promotion_not_allowed);
    LLD_CHECK_EQ(game.play("a1a2q").refusal, Refusal::promotion_not_allowed);
    Game start;
    LLD_CHECK_EQ(start.play("e2e4q").refusal, Refusal::promotion_not_allowed);
}

// ---- AC 3: validation with reasons -------------------------------------------

LLD_TEST(ac_3_1_each_refusal_names_the_rule_broken) {
    Game game;
    const Verdict empty = game.play("e3e4");
    LLD_CHECK_EQ(empty.refusal, Refusal::empty_square);
    LLD_CHECK_EQ(empty.text, std::string("e3e4: there is no piece on e3"));
    const Verdict theirs = game.play("e7e5");
    LLD_CHECK_EQ(theirs.refusal, Refusal::not_your_piece);
    LLD_CHECK_EQ(theirs.text, std::string("e7e5: it is White's turn"));
    const Verdict knight = game.play("g1g3");
    LLD_CHECK_EQ(knight.refusal, Refusal::illegal_for_piece);
    LLD_CHECK_EQ(knight.text, std::string("g1g3: a knight cannot move from g1 to g3 here"));
    LLD_CHECK_EQ(game.play("e2e5").refusal, Refusal::illegal_for_piece);   // too far
    LLD_CHECK_EQ(game.play("f1c4").refusal, Refusal::illegal_for_piece);   // blocked by e2
    LLD_CHECK_EQ(game.play("a1a2").refusal, Refusal::illegal_for_piece);   // own piece there
    LLD_CHECK_EQ(game.play("e2e2").refusal, Refusal::illegal_for_piece);   // not a move
    LLD_CHECK_EQ(game.play("e1g1").refusal, Refusal::castle_path_blocked);
    LLD_CHECK(game.history().empty());
}

LLD_TEST(ac_3_2_a_move_that_leaves_the_own_king_attacked_is_refused) {
    Game pinned = from_fen("4k3/4r3/8/8/8/8/4B3/4K3 w - - 0 1");
    const Verdict verdict = pinned.play("e2d3");
    LLD_CHECK_EQ(verdict.refusal, Refusal::leaves_king_in_check);
    LLD_CHECK_EQ(verdict.text, std::string("e2d3: that would leave White's king in check"));
    Game king = from_fen("4k3/8/8/8/8/8/3r4/4K3 w - - 0 1");
    LLD_CHECK_EQ(king.play("e1e2").refusal, Refusal::leaves_king_in_check);  // still on rank 2
    LLD_CHECK(king.play("e1d2").accepted());                                // taking the rook is fine
    // In check, only moves that end the check are legal.
    Game checked = from_fen("4k3/8/8/8/8/8/8/r3K2N w - - 0 1");
    LLD_CHECK_EQ(checked.play("h1g3").refusal, Refusal::leaves_king_in_check);
    LLD_CHECK_EQ(checked.legal_moves().size(), std::size_t{3});  // Kd2, Ke2, Kf2: rank 1 is attacked
}

LLD_TEST(ac_3_3_a_refused_move_changes_nothing) {
    Game game;
    play_all(game, {"e2e4"});
    const Position before = game.position();
    for (std::string_view bad : {"e4e5x", "e4e5", "d2d4", "e8e7", "d8h4"}) {
        LLD_CHECK(!game.play(bad).accepted());
    }
    LLD_CHECK(game.position() == before);
    LLD_CHECK_EQ(game.history().size(), std::size_t{1});
}

// ---- AC 4: check, mate, stalemate, and the end of the game -----------------

LLD_TEST(ac_4_1_scholars_mate_is_a_win_for_white) {
    Game game;
    const Verdict last = play_all(game, {"e2e4", "e7e5", "f1c4", "b8c6", "d1h5", "g8f6", "h5f7"});
    LLD_CHECK_EQ(game.state(), GameState::white_wins);
    LLD_CHECK_EQ(last.text, std::string("played h5f7: checkmate, White wins"));
    LLD_CHECK(game.position().in_check(Color::black));
    LLD_CHECK(game.legal_moves().empty());
}

LLD_TEST(ac_4_2_fools_mate_is_a_win_for_black) {
    Game game;
    play_all(game, {"f2f3", "e7e5", "g2g4", "d8h4"});
    LLD_CHECK_EQ(game.state(), GameState::black_wins);
}

LLD_TEST(ac_4_3_no_legal_move_without_check_is_stalemate) {
    Game simple = from_fen("7k/8/6K1/8/8/8/8/5Q2 w - - 0 1");
    play_all(simple, {"f1f7"});
    LLD_CHECK_EQ(simple.state(), GameState::draw_by_stalemate);
    LLD_CHECK(!simple.position().in_check(Color::black));
    // Sam Loyd's ten-move stalemate from the start position.
    Game loyd;
    play_all(loyd, {"e2e3", "a7a5", "d1h5", "a8a6", "h5a5", "h7h5", "h2h4", "a6h6", "a5c7", "f7f6",
                    "c7d7", "e8f7", "d7b7", "d8d3", "b7b8", "d3h7", "b8c8", "f7g6", "c8e6"});
    LLD_CHECK_EQ(loyd.state(), GameState::draw_by_stalemate);
}

LLD_TEST(ac_4_4_fifty_moves_without_capture_or_pawn_move_draw_unless_it_is_mate) {
    Game game = from_fen("8/8/8/4k3/8/8/8/R3K3 w - - 98 60");
    play_all(game, {"a1a2"});
    LLD_CHECK_EQ(game.state(), GameState::in_progress);  // 99 half-moves
    play_all(game, {"e5e4"});
    LLD_CHECK_EQ(game.state(), GameState::draw_by_fifty_moves);
    // A capture or a pawn move starts the count again.
    Game reset = from_fen("8/8/8/4k3/8/8/4P3/R3K3 w - - 99 60");
    play_all(reset, {"e2e3"});
    LLD_CHECK_EQ(reset.position().halfmove_clock(), 0);
    LLD_CHECK_EQ(reset.state(), GameState::in_progress);
    // Mate on the hundredth half-move is still mate.
    Game mate = from_fen("7k/8/6K1/8/8/8/8/R7 w - - 99 80");
    play_all(mate, {"a1a8"});
    LLD_CHECK_EQ(mate.state(), GameState::white_wins);
}

LLD_TEST(ac_4_5_no_move_is_accepted_after_the_game_has_ended) {
    Game game;
    play_all(game, {"f2f3", "e7e5", "g2g4", "d8h4"});
    const Verdict verdict = game.play("a2a3");
    LLD_CHECK_EQ(verdict.refusal, Refusal::game_over);
    LLD_CHECK_EQ(verdict.text, std::string("a2a3: the game is over (checkmate, Black wins)"));
    LLD_CHECK(game.legal_moves().empty());
    // A game may start from a finished position.
    LLD_CHECK_EQ(from_fen("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1").state(), GameState::draw_by_stalemate);
}

LLD_TEST(ac_4_6_check_that_can_be_answered_is_not_mate) {
    Game game;
    play_all(game, {"e2e4", "f7f6", "d1h5"});
    LLD_CHECK(game.position().in_check(Color::black));
    LLD_CHECK_EQ(game.state(), GameState::in_progress);
    LLD_CHECK_EQ(game.legal_moves().size(), std::size_t{1});  // only g7g6 blocks
    LLD_CHECK(game.legal_moves().front() == move("g7g6"));
}

// ---- AC 5: undo and redo ----------------------------------------------------

LLD_TEST(ac_5_1_undo_restores_the_exact_position_after_every_kind_of_move) {
    struct Case {
        std::string_view fen;
        std::string_view move;
    };
    for (const Case& c : {Case{castling_fen, "e1g1"}, Case{castling_fen, "e1c1"},
                          Case{castling_fen, "a1a8"},  // takes a rook: both sides lose a right
                          Case{"rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3", "e5f6"},
                          Case{"1r5k/P7/8/8/8/8/8/K7 w - - 0 1", "a7b8q"},
                          Case{start_fen, "e2e4"},  // leaves an en passant square
                          Case{"8/8/8/4k3/8/8/8/R3K3 w - - 37 60", "a1a2"}}) {
        Game game = from_fen(c.fen);
        const Position before = game.position();
        LLD_CHECK(game.play(c.move).accepted());
        LLD_CHECK(!(game.position() == before));
        LLD_CHECK(game.undo().accepted());
        LLD_CHECK(game.position() == before);
        LLD_CHECK_EQ(game.position().to_fen(), std::string(c.fen));
    }
}

LLD_TEST(ac_5_2_redo_plays_the_move_again_and_a_new_move_forgets_it) {
    Game game;
    play_all(game, {"e2e4", "e7e5", "g1f3"});
    const Position after_three = game.position();
    LLD_CHECK(game.undo().accepted());
    LLD_CHECK(game.undo().accepted());
    const Verdict redone = game.redo();
    LLD_CHECK(redone.accepted());
    LLD_CHECK_EQ(redone.text, std::string("played again e7e5"));
    LLD_CHECK(game.redo().accepted());
    LLD_CHECK(game.position() == after_three);
    LLD_CHECK_EQ(game.history().size(), std::size_t{3});

    LLD_CHECK(game.undo().accepted());
    play_all(game, {"b1c3"});  // a different third move
    LLD_CHECK_EQ(game.redo().refusal, Refusal::nothing_to_redo);
}

LLD_TEST(ac_5_3_undo_and_redo_with_nothing_to_do_are_refused) {
    Game game;
    LLD_CHECK_EQ(game.undo().refusal, Refusal::nothing_to_undo);
    LLD_CHECK_EQ(game.redo().refusal, Refusal::nothing_to_redo);
    LLD_CHECK_EQ(game.position().to_fen(), std::string(start_fen));
}

LLD_TEST(ac_5_4_undoing_a_mate_reopens_the_game) {
    Game game;
    play_all(game, {"f2f3", "e7e5", "g2g4", "d8h4"});
    LLD_CHECK(game.undo().accepted());
    LLD_CHECK_EQ(game.state(), GameState::in_progress);
    play_all(game, {"d8g5"});
    LLD_CHECK_EQ(game.state(), GameState::in_progress);
    LLD_CHECK_EQ(game.redo().refusal, Refusal::nothing_to_redo);  // the new move cleared d8h4
}

// [snippet:random-undo]
LLD_TEST(ac_5_5_random_games_undo_and_redo_through_exactly_the_same_positions) {
    std::mt19937 random(20261128);  // fixed seed: the same games every run
    int seen[4] = {0, 0, 0, 0};     // how often each MoveKind was played
    std::uniform_int_distribution<int> coin(0, 1);
    for (int round = 0; round < 20; ++round) {
        Game game;
        std::vector<Position> positions{game.position()};
        while (game.state() == GameState::in_progress && game.history().size() < 150) {
            const std::vector<Move> moves = game.legal_moves();
            std::vector<Move> specials;
            for (const Move& m : moves) {
                if (special(game.position(), m)) specials.push_back(m);
            }
            // Half the time, if there is one, play a special move.
            const bool prefer_special = !specials.empty() && coin(random) == 1;
            const std::vector<Move>& choices = prefer_special ? specials : moves;
            // pick(random) gives an index from 0 to size - 1, every one equally likely.
            std::uniform_int_distribution<std::size_t> pick(0, choices.size() - 1);
            LLD_CHECK(game.play(choices[pick(random)]).accepted());
            // The enum's value (0 to 3) as an index: count this kind of move.
            ++seen[static_cast<int>(game.history().back().kind)];
            positions.push_back(game.position());
        }
        // Back to the start, one position at a time, then forward again.
        for (std::size_t i = positions.size() - 1; i > 0; --i) {
            LLD_CHECK(game.undo().accepted());
            LLD_CHECK(game.position() == positions[i - 1]);
        }
        LLD_CHECK_EQ(game.undo().refusal, Refusal::nothing_to_undo);
        for (std::size_t i = 1; i < positions.size(); ++i) {
            LLD_CHECK(game.redo().accepted());
            LLD_CHECK(game.position() == positions[i]);
        }
    }
    // The games covered every kind of move, so undo was tested on each.
    for (int count : seen) LLD_CHECK(count > 0);
}
// [/snippet:random-undo]
