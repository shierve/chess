#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <algorithm>
#include <map>
#include "../src/movegeneration/movegen.cpp"
#include "../src/board/board.cpp"
#include "../src/evaluation/evaluation.cpp"
#include "../src/search/search.cpp"
#include "../src/uci/uci.cpp"
using namespace std;

u64 movenumber(u16 from, u16 to, u16 promoted = 0) {
    return (promoted << 12) | (from << 6) | to;
}

u64 movenumber(u32 move) {
    return movenumber(Move::from(move), Move::to(move), Move::promotedTo(move));
}

u64 movenumber(string from_s, string to_s, u16 promoted = 0) {
    int from = fromAlgebraic(from_s);
    int to = fromAlgebraic(to_s);
    return movenumber(from, to, promoted);
}

vector<u64> getMoveNumbers(Game g, bool debug = false) {
    vector<u32> moves = Movegen::getMoves(g);
    vector<u64> moveNumbers;
    for (u32 move : moves) {
        if (debug) {
            cout << toAlgebraic(Move::from(move)) << "->" << toAlgebraic(Move::to(move)) << endl;
        }
        moveNumbers.push_back(movenumber(move));
    }
    return moveNumbers;
}

bool exists(vector<u64> v, u64 x) {
    return find(v.begin(), v.end(), x) != v.end();
}

void moveGenerationTests() {
    vector<u64> moves;

    // Initial position
    moves = getMoveNumbers(Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    assert(moves.size() == 20);

    // Sicilian defense (1. e4 c5)
    moves = getMoveNumbers(Game::fromFEN("rnbqkbnr/pp1ppppp/8/2p5/4P3/8/PPPP1PPP/RNBQKBNR w KQkq c6 0 2"));
    assert(moves.size() == 30);
    assert(exists(moves, movenumber("a2", "a3")));
    assert(exists(moves, movenumber("a2", "a4")));
    assert(exists(moves, movenumber("b1", "a3")));
    assert(exists(moves, movenumber("b1", "c3")));
    assert(exists(moves, movenumber("g1", "e2")));
    assert(exists(moves, movenumber("f1", "e2")));
    assert(exists(moves, movenumber("f1", "d3")));
    assert(exists(moves, movenumber("f1", "c4")));
    assert(exists(moves, movenumber("e1", "e2")));
    assert(exists(moves, movenumber("d1", "e2")));
    assert(exists(moves, movenumber("d1", "h5")));

    // En passant (white)
    moves = getMoveNumbers(Game::fromFEN("5k2/8/8/3pP2r/8/8/8/K7 w - d6 0 1"));
    assert(moves.size() == 5);
    assert(exists(moves, movenumber("e5", "d6")));

    // En passant (black)
    moves = getMoveNumbers(Game::fromFEN("k6K/8/8/4p3/3pP2R/8/8/8 b - e3 0 1"));
    assert(moves.size() == 5);
    assert(exists(moves, movenumber("d4", "e3")));

    // En passant revealed check (white)
    moves = getMoveNumbers(Game::fromFEN("5k2/8/8/K2pP2r/8/8/8/8 w - d6 0 1"));
    assert(moves.size() == 6);
    assert(exists(moves, movenumber("e5", "e6")));
    assert(!exists(moves, movenumber("e5", "d6")));

    // En passant revealed check (black)
    moves = getMoveNumbers(Game::fromFEN("7K/8/8/4p3/k2pP2R/8/8/8 b - e3 0 1"));
    assert(moves.size() == 6);
    assert(exists(moves, movenumber("d4", "d3")));
    assert(!exists(moves, movenumber("d4", "e3")));

    // Pinned rook
    moves = getMoveNumbers(Game::fromFEN("5k2/8/8/K3R2r/8/8/8/8 w - - 1 20"));
    assert(moves.size() == 11);
    assert(exists(moves, movenumber("e5", "h5")));
    assert(!exists(moves, movenumber("e5", "e6")));

    // Check with rook
    moves = getMoveNumbers(Game::fromFEN("7k/8/8/K3r3/3B1P2/8/8/8 w - - 0 1"));
    assert(moves.size() == 7);
    assert(exists(moves, movenumber("f4", "e5")));
    assert(exists(moves, movenumber("d4", "e5")));
    assert(!exists(moves, movenumber("a5", "b5")));

    // Check with knight on black
    moves = getMoveNumbers(Game::fromFEN("7k/2q2N2/8/8/8/8/8/K7 b - - 0 1"));
    assert(moves.size() == 4);
    assert(exists(moves, movenumber("c7", "f7")));

    // knight on corner + same team piece block
    moves = getMoveNumbers(Game::fromFEN("7k/8/8/8/8/6P1/8/K6N w - - 0 1"));
    assert(moves.size() == 5);
    assert(exists(moves, movenumber("h1", "f2")));
    assert(!exists(moves, movenumber("h1", "g3")));

    // checkmate on black
    moves = getMoveNumbers(Game::fromFEN("1R5k/3R4/8/8/8/8/8/K7 b - - 0 1"));
    assert(moves.size() == 0);

    // castling white both sides
    moves = getMoveNumbers(Game::fromFEN("7k/8/8/8/8/8/P6P/R3K2R w KQ - 0 1"));
    assert(exists(moves, movenumber("e1", "g1")));
    assert(exists(moves, movenumber("e1", "c1")));

    // castling black both sides
    moves = getMoveNumbers(Game::fromFEN("r3k2r/8/8/8/8/8/P6P/R3K2R b KQkq - 0 1"));
    assert(exists(moves, movenumber("e8", "g8")));
    assert(exists(moves, movenumber("e8", "c8")));

    // Checkmate with rook on black
    moves = getMoveNumbers(Game::fromFEN("8/k7/8/1R6/R7/8/8/K7 b - - 3 2"));
    assert(moves.size() == 0);

    // Checkmate with rook on white
    moves = getMoveNumbers(Game::fromFEN("8/K7/8/1r6/r7/8/8/k7 w - - 3 2"));
    assert(moves.size() == 0);

    // Kiwipette position
    moves = getMoveNumbers(Game::fromFEN("r3k2r/pbppqpb1/1n2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R4K1R w kq - 2 2"));
    assert(moves.size() == 46);

    // En passant evasion
    moves = getMoveNumbers(Game::fromFEN("8/8/3p4/1Pp3kr/1K3R2/8/4P1P1/8 w - c6 0 3"));
    assert(moves.size() == 7);

    // Evasion promotion
    moves = getMoveNumbers(Game::fromFEN("r1bqkbnr/pppp1ppp/2n5/8/8/3B1N2/PPP2pPP/RNB1QK1R b kq - 0 7"));
    assert(exists(moves, movenumber(13, 4, QUEEN)));
    assert(!exists(moves, movenumber(13, 4)));

    // Evasion pinned pawn
    moves = getMoveNumbers(Game::fromFEN("k3r3/8/8/8/8/3n4/4P3/4K3 w - - 0 1"));
    assert(!exists(moves, movenumber("e2", "d3")));
}

void moveApplicationTests() {
    // Initial position
    string fen = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1").getFEN();
    assert(fen == "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

    // Sicilian defense (1. e4 c5) (2. Nf3)
    Game game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    auto ui1 = game.makeMove(Move::Move(fromAlgebraic("e2"), fromAlgebraic("e4"), PAWN, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.getFEN() == "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
    auto ui2 = game.makeMove(Move::Move(fromAlgebraic("c7"), fromAlgebraic("c5"), PAWN, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.getFEN() == "rnbqkbnr/pp1ppppp/8/2p5/4P3/8/PPPP1PPP/RNBQKBNR w KQkq c6 0 2");
    auto ui3 = game.makeMove(Move::Move(fromAlgebraic("g1"), fromAlgebraic("f3"), KNIGHT, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.getFEN() == "rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2");
    game.unmakeMove(Move::Move(fromAlgebraic("g1"), fromAlgebraic("f3"), KNIGHT, NO_PIECE, NO_PIECE, false, false, false), ui3);
    game.unmakeMove(Move::Move(fromAlgebraic("c7"), fromAlgebraic("c5"), PAWN, NO_PIECE, NO_PIECE, false, false, false), ui2);
    game.unmakeMove(Move::Move(fromAlgebraic("e2"), fromAlgebraic("e4"), PAWN, NO_PIECE, NO_PIECE, false, false, false), ui1);
    assert(game.getFEN() == "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

    // White castling
    game = Game::fromFEN("7k/8/8/8/8/8/P6P/R3K2R w KQ - 0 1");
    auto ui = game.makeMove(Move::Move(fromAlgebraic("e1"), fromAlgebraic("g1"), KING, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.getFEN() == "7k/8/8/8/8/8/P6P/R4RK1 b - - 1 1");
    game.unmakeMove(Move::Move(fromAlgebraic("e1"), fromAlgebraic("g1"), KING, NO_PIECE, NO_PIECE, false, false, false), ui);
    game.makeMove(Move::Move(fromAlgebraic("e1"), fromAlgebraic("c1"), KING, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.getFEN() == "7k/8/8/8/8/8/P6P/2KR3R b - - 1 1");

    // Black castling
    game = Game::fromFEN("r3k2r/8/8/8/8/8/P6P/R3K2R b KQkq - 0 1");
    ui = game.makeMove(Move::Move(fromAlgebraic("e8"), fromAlgebraic("g8"), KING, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.getFEN() == "r4rk1/8/8/8/8/8/P6P/R3K2R w KQ - 1 2");
    game.unmakeMove(Move::Move(fromAlgebraic("e8"), fromAlgebraic("g8"), KING, NO_PIECE, NO_PIECE, false, false, false), ui);
    game.makeMove(Move::Move(fromAlgebraic("e8"), fromAlgebraic("c8"), KING, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.getFEN() == "2kr3r/8/8/8/8/8/P6P/R3K2R w KQ - 1 2");

    // En passant (white)
    game = Game::fromFEN("5k2/8/8/3pP2r/8/8/8/K7 w - d6 0 1");
    ui = game.makeMove(Move::Move(fromAlgebraic("e5"), fromAlgebraic("d6"), PAWN, PAWN, NO_PIECE, true, false, false));
    assert(game.getFEN() == "5k2/8/3P4/7r/8/8/8/K7 b - - 0 1");
    game.unmakeMove(Move::Move(fromAlgebraic("e5"), fromAlgebraic("d6"), PAWN, PAWN, NO_PIECE, true, false, false), ui);
    assert(game.getFEN() == "5k2/8/8/3pP2r/8/8/8/K7 w - d6 0 1");

    // En passant (black)
    game = Game::fromFEN("k6K/8/8/4p3/3pP2R/8/8/8 b - e3 0 1");
    ui = game.makeMove(Move::Move(fromAlgebraic("d4"), fromAlgebraic("e3"), PAWN, PAWN, NO_PIECE, true, false, false));
    assert(game.getFEN() == "k6K/8/8/4p3/7R/4p3/8/8 w - - 0 2");
    game.unmakeMove(Move::Move(fromAlgebraic("d4"), fromAlgebraic("e3"), PAWN, PAWN, NO_PIECE, true, false, false), ui); 
    assert(game.getFEN() == "k6K/8/8/4p3/3pP2R/8/8/8 b - e3 0 1");

    game = Game::fromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    ui = game.makeMove(Move::Move(fromAlgebraic("d2"), fromAlgebraic("c1"), BISHOP, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.getFEN() == "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPP1BPPP/R1B1K2R b KQkq - 1 1");
    game.unmakeMove(Move::Move(fromAlgebraic("d2"), fromAlgebraic("c1"), BISHOP, NO_PIECE, NO_PIECE, false, false, false), ui); 
    assert(game.getFEN() == "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
}

void perftTests() {
    // Starting position
    Game game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    assert(perft(game, 1) == 20);
    assert(perft(game, 2) == 400);
    assert(perft(game, 3) == 8902);
    assert(perft(game, 4) == 197281);
    assert(perft(game, 5) == 4865609);

    // Kiwipete
    game = Game::fromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    assert(perft(game, 3) == 97862);
    assert(perft(game, 4) == 4085603);
    // assert(perft(game, 5) == 193690690);

    // Tests promotions
    game = Game::fromFEN("n1n5/PPPk4/8/8/8/8/4Kppp/5N1N b - - 0 1");
    assert(perft(game, 5) == 3605103);

    game = Game::fromFEN("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1");
    assert(perft(game, 5) == 674624);

    // Position 4 and its colour mirror
    game = Game::fromFEN("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1");
    assert(perft(game, 4) == 422333);
    game = Game::fromFEN("r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1");
    assert(perft(game, 4) == 422333);

    // Position 5
    game = Game::fromFEN("rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8");
    assert(perft(game, 4) == 2103487);

    // Position 6
    game = Game::fromFEN("r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10");
    assert(perft(game, 4) == 3894594);
}

void zobristTests() {
    // Test that all zobrist numbers are different
    vector<u64> zobristNumbers;
    for (int piece = 1; piece <= 6; piece++) {
        for (int square = 0; square < 64; square++) {
            u64 w = Zobrist::getWhitePieceHash(piece, square);
            assert(!exists(zobristNumbers, w));
            zobristNumbers.push_back(w);
            u64 b = Zobrist::getBlackPieceHash(piece, square);
            assert(!exists(zobristNumbers, b));
            zobristNumbers.push_back(b);
        }
    }
    u64 z1 = Zobrist::getBlackTurn();
    assert(!exists(zobristNumbers, z1));
    zobristNumbers.push_back(z1);
    u64 z2 = Zobrist::getWhiteCastleKingside();
    assert(!exists(zobristNumbers, z2));
    zobristNumbers.push_back(z2);
    u64 z3 = Zobrist::getWhiteCastleQueenside();
    assert(!exists(zobristNumbers, z3));
    zobristNumbers.push_back(z3);
    u64 z4 = Zobrist::getBlackCastleKingside();
    assert(!exists(zobristNumbers, z4));
    zobristNumbers.push_back(z4);
    u64 z5 = Zobrist::getBlackCastleQueenside();
    assert(!exists(zobristNumbers, z5));
    zobristNumbers.push_back(z5);
    for (int i = 0; i <=7; i++) {
        u64 z = Zobrist::getEnPassantFile(i);
        assert(!exists(zobristNumbers, z));
        zobristNumbers.push_back(z);
    }

    // Test the zobrist hashes are consistent by making and unmaking moves

    Game game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    u64 zob1 = game.zobristHash;
    game.makeMove(Move::Move(fromAlgebraic("g1"), fromAlgebraic("f3"), KNIGHT, NO_PIECE, NO_PIECE, false, false, false));
    game.makeMove(Move::Move(fromAlgebraic("b8"), fromAlgebraic("a6"), KNIGHT, NO_PIECE, NO_PIECE, false, false, false));
    game.makeMove(Move::Move(fromAlgebraic("f3"), fromAlgebraic("g1"), KNIGHT, NO_PIECE, NO_PIECE, false, false, false));
    game.makeMove(Move::Move(fromAlgebraic("a6"), fromAlgebraic("b8"), KNIGHT, NO_PIECE, NO_PIECE, false, false, false));
    assert(zob1 == game.zobristHash);

    game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    game.makeMove(Move::Move(fromAlgebraic("g1"), fromAlgebraic("h3"), KNIGHT, NO_PIECE, NO_PIECE, false, false, false));
    game.makeMove(Move::Move(fromAlgebraic("d7"), fromAlgebraic("d5"), PAWN, NO_PIECE, NO_PIECE, false, false, false));
    game.makeMove(Move::Move(fromAlgebraic("e2"), fromAlgebraic("e4"), PAWN, NO_PIECE, NO_PIECE, false, false, false));
    game.makeMove(Move::Move(fromAlgebraic("d5"), fromAlgebraic("e4"), PAWN, PAWN, NO_PIECE, false, false, false));
    game.makeMove(Move::Move(fromAlgebraic("f1"), fromAlgebraic("d3"), BISHOP, NO_PIECE, NO_PIECE, false, false, false));
    game.makeMove(Move::Move(fromAlgebraic("e4"), fromAlgebraic("d3"), PAWN, BISHOP, NO_PIECE, false, false, false));
    Game g = Game::fromFEN(game.getFEN());
    assert(game.zobristHash == g.zobristHash);

    // White castling
    game = Game::fromFEN("7k/8/8/8/8/8/P6P/R3K2R w KQ - 0 1");
    auto ui = game.makeMove(Move::Move(fromAlgebraic("e1"), fromAlgebraic("g1"), KING, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.zobristHash == Game::fromFEN(game.getFEN()).zobristHash);
    game.unmakeMove(Move::Move(fromAlgebraic("e1"), fromAlgebraic("g1"), KING, NO_PIECE, NO_PIECE, false, false, false), ui);
    game.makeMove(Move::Move(fromAlgebraic("e1"), fromAlgebraic("c1"), KING, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.zobristHash == Game::fromFEN(game.getFEN()).zobristHash);

    // Black castling
    game = Game::fromFEN("r3k2r/8/8/8/8/8/P6P/R3K2R b KQkq - 0 1");
    ui = game.makeMove(Move::Move(fromAlgebraic("e8"), fromAlgebraic("g8"), KING, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.zobristHash == Game::fromFEN(game.getFEN()).zobristHash);
    game.unmakeMove(Move::Move(fromAlgebraic("e8"), fromAlgebraic("g8"), KING, NO_PIECE, NO_PIECE, false, false, false), ui);
    game.makeMove(Move::Move(fromAlgebraic("e8"), fromAlgebraic("c8"), KING, NO_PIECE, NO_PIECE, false, false, false));
    assert(game.zobristHash == Game::fromFEN(game.getFEN()).zobristHash);

    // En passant (white)
    game = Game::fromFEN("5k2/8/8/3pP2r/8/8/8/K7 w - d6 0 1");
    game.makeMove(Move::Move(fromAlgebraic("e5"), fromAlgebraic("d6"), PAWN, PAWN, NO_PIECE, true, false, false));
    assert(game.zobristHash == Game::fromFEN(game.getFEN()).zobristHash);

    // En passant (black)
    game = Game::fromFEN("k6K/8/8/4p3/3pP2R/8/8/8 b - e3 0 1");
    game.makeMove(Move::Move(fromAlgebraic("d4"), fromAlgebraic("e3"), PAWN, PAWN, NO_PIECE, true, false, false));
    assert(game.zobristHash == Game::fromFEN(game.getFEN()).zobristHash);
}

bool moveChecks(u16 from, u16 to, vector<u32> &moves) {
    u32 move = 0;
    for (u32 m : moves) {
        if (Move::from(m) == from && Move::to(m) == to) {
            move = m;
            break;
        }
    }
    return move != 0 && Move::isCheck(move);
}

void checkDetectionTests() {
    // Direct Rook Check
    Game game = Game::fromFEN("k/8/8/8/8/8/8/6RK w - - 1 0");
    auto moves = Movegen::getMoves(game);
    assert(moveChecks(fromAlgebraic("g1"), fromAlgebraic("a1"), moves));

    // Discovered Rook check by pawn capture
    game = Game::fromFEN("k/1p6/P7/8/8/8/8/R6K w - - 1 0");
    moves = Movegen::getMoves(game);
    assert(moveChecks(fromAlgebraic("a6"), fromAlgebraic("b7"), moves));

    // Discovered Bishop check by Rook move
    game = Game::fromFEN("5k1r/1R2R3/p3p1pp/4b3/1B1r4/4n3/P1P1K3/8 w - - 1 3");
    moves = Movegen::getMoves(game);
    assert(moveChecks(fromAlgebraic("e7"), fromAlgebraic("g7"), moves));

    // False discovered check by ep capture
    game = Game::fromFEN("k7/8/8/pP6/8/8/8/R6K w - a6 1 0");
    moves = Movegen::getMoves(game);
    assert(!moveChecks(fromAlgebraic("b5"), fromAlgebraic("a6"), moves));
}

void seeTests() {
    int P_VAL = basePieceValue[PAWN].opening;
    int N_VAL = basePieceValue[KNIGHT].opening;
    int B_VAL = basePieceValue[BISHOP].opening;
    int R_VAL = basePieceValue[ROOK].opening;
    int Q_VAL = basePieceValue[QUEEN].opening;
    int K_VAL = basePieceValue[KING].opening;

    Game game = Game::fromFEN("r1b1kb1r/p1p2ppp/1pn1pn2/3q4/5B2/2NP1N2/PPP2PPP/R2QKB1R w KQkq - 0 7");
    u32 move = game.getMoveFromString("c3d5");
    int see = SEE::captureSee(game, move);
    assert(see == Q_VAL - N_VAL);

    game = Game::fromFEN("r1b1kb1r/p1p2ppp/1pn1pn2/3q4/4PB2/2NP1B2/PPP2PPP/R2QK2R w KQkq - 0 7");
    move = game.getMoveFromString("e4d5");
    see = SEE::captureSee(game, move);
    assert(see == Q_VAL);
    move = game.getMoveFromString("c3d5");
    see = SEE::captureSee(game, move);
    assert(see == Q_VAL - N_VAL + P_VAL);

    game = Game::fromFEN("r1b2rk1/p1p3pp/1pn5/2bn4/8/3P4/PPPB1PPP/R2QR1K1 b - - 5 11");
    move = game.getMoveFromString("f8f2");
    see = SEE::captureSee(game, move);
    assert(see == P_VAL);
    game = Game::fromFEN("r1b2rk1/p1p3pp/1pn5/3n4/8/3P4/PPPB1PPP/R2QR1K1 b - - 5 11");
    move = game.getMoveFromString("f8f2");
    see = SEE::captureSee(game, move);
    assert(see == P_VAL - R_VAL);

    // Promotion capture (counts as if it stays a pawn)
    game = Game::fromFEN("k3n2r/3P4/8/8/8/8/8/1K2R3 w - - 0 1");
    move = game.getMoveFromString("d7e8q");
    see = SEE::captureSee(game, move);
    assert(see == N_VAL);
}

// Flips the board vertically and swaps colours, so the result is the same position for the other side
string mirrorFEN(const string &fen) {
    vector<string> fields;
    string field = "";
    for (char c : fen) {
        if (c == ' ') {
            fields.push_back(field);
            field = "";
        } else {
            field += c;
        }
    }
    fields.push_back(field);

    vector<string> ranks;
    string rank = "";
    for (char c : fields[0]) {
        if (c == '/') {
            ranks.push_back(rank);
            rank = "";
        } else {
            rank += isalpha(c) ? (isupper(c) ? tolower(c) : toupper(c)) : c;
        }
    }
    ranks.push_back(rank);
    string board = "";
    for (int i = ranks.size() - 1; i >= 0; i--) {
        board += ranks[i];
        if (i > 0) board += '/';
    }

    string castling = "";
    for (char c : string("KQkq")) {
        char swapped = isupper(c) ? tolower(c) : toupper(c);
        if (fields[2].find(swapped) != string::npos) castling += c;
    }
    if (castling == "") castling = "-";

    string enPassant = fields[3];
    if (enPassant != "-") enPassant[1] = '1' + ('8' - enPassant[1]);

    return board + " " + (fields[1] == "w" ? "b" : "w") + " " + castling + " " + enPassant + " " + fields[4] + " " + fields[5];
}

u32 findMove(Game &game, const string &move) {
    for (u32 m : Movegen::getMoves(game)) {
        if (moveString(m) == move) return m;
    }
    return NO_MOVE;
}

// Bugs that perft on the standard positions does not reach
void regressionTests() {
    // En passant along a pin: the pawn stays on the b8-h2 diagonal
    Game game = Game::fromFEN("1b3k2/8/8/3pP3/8/6K1/8/8 w - d6 0 2");
    assert(findMove(game, "e5d6") != NO_MOVE);

    // En passant where the capturing pawn keeps blocking the d-file
    game = Game::fromFEN("3r1k2/8/8/3pP3/8/8/8/3K4 w - d6 0 2");
    assert(findMove(game, "e5d6") != NO_MOVE);

    // Promoting while in check: bxa8 with every piece, plus two king moves
    game = Game::fromFEN("r6k/1P6/8/8/8/8/8/K7 w - - 0 1");
    assert(Movegen::getMoves(game).size() == 6);

    // Black promotions hash the promoted piece
    game = Game::fromFEN("8/8/8/8/8/7k/p7/7K b - - 0 1");
    Game knight = game;
    game.makeMove(findMove(game, "a2a1q"));
    knight.makeMove(findMove(knight, "a2a1n"));
    assert(game.zobristHash != knight.zobristHash);
    assert(game.zobristHash == Game::fromFEN(game.getFEN()).zobristHash);

    // SEE on an en passant capture leaves the board as it was
    game = Game::fromFEN("5k2/8/8/3pP3/8/8/8/K7 w - d6 0 2");
    SEE::captureSee(game, findMove(game, "e5d6"));
    assert(game.getFEN() == "5k2/8/8/3pP3/8/8/8/K7 w - d6 0 2");

    // Checks are never quiet, for either colour
    game = Game::fromFEN("7k/8/8/8/8/8/R7/K7 w - - 0 1");
    assert(!Move::isQuiet(findMove(game, "a2a8")));
    game = Game::fromFEN("k7/r7/8/8/8/8/8/7K b - - 0 1");
    assert(!Move::isQuiet(findMove(game, "a7a1")));

    // A halfmove clock larger than the game history
    game = Game::fromFEN("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 40 60");
    game.makeMove(findMove(game, "a1a2"));
    game.makeMove(findMove(game, "a8a7"));
    assert(!isRepetition(game));
    assert(!isThreefoldRepetition(game));

    // UCI mate scores count moves, not plies
    assert(UCI::scoreString(whiteMateIn(1)) == "mate 1");
    assert(UCI::scoreString(whiteMateIn(4)) == "mate 4");
    assert(UCI::scoreString(-CHECKMATE) == "mate 0");
    assert(UCI::scoreString(-CHECKMATE + 2) == "mate -1");
    assert(UCI::scoreString(-CHECKMATE + 8) == "mate -4");
    assert(UCI::scoreString(35) == "cp 35");
}

map<string, int> violations;

// Walks the tree checking incremental state against state rebuilt from scratch
void checkInvariants(Game &game, int depth) {
    if (game.zobristHash != Game::fromFEN(game.getFEN()).zobristHash) violations["incremental hash differs from FEN hash"]++;
    if (game.isCheck != game.isInCheckForce()) violations["isCheck flag wrong"]++;
    for (int square = 0; square < 64; square++) {
        if (game.board.pieces[square] != game.board.getPieceAtBB(square)) {
            violations["piece array differs from bitboards"]++;
            break;
        }
    }
    if (depth == 0) return;

    auto moves = Movegen::getMoves(game);
    if (!game.isCheck) {
        for (u32 capture : Movegen::getCaptures(game)) {
            if (find(moves.begin(), moves.end(), capture) == moves.end()) violations["capture missing from move list"]++;
        }
    }
    for (u32 move : moves) {
        string fen = game.getFEN();
        u64 hash = game.zobristHash;
        auto ui = game.makeMove(move);
        if (Move::isCheck(move) != game.isInCheckForce()) violations["move check flag wrong"]++;
        checkInvariants(game, depth - 1);
        game.unmakeMove(move, ui);
        if (game.getFEN() != fen || game.zobristHash != hash) violations["unmakeMove does not restore"]++;
    }
}

void invariantTests() {
    vector<string> fens = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
        "n1n5/PPPk4/8/8/8/8/4Kppp/5N1N b - - 0 1",
    };
    for (string fen : fens) {
        for (string f : {fen, mirrorFEN(fen)}) {
            Game game = Game::fromFEN(f);
            checkInvariants(game, 3);
        }
    }
    for (auto &[name, count] : violations) {
        cout << "Invariant violated: " << name << " (" << count << " times)" << endl;
    }
    assert(violations.empty());
}

// The evaluation must not depend on which colour has the position
void evalSymmetryTests() {
    vector<string> fens = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "r1b1k1nr/pppp1ppp/3bpn2/1B6/4P2q/P1NP3N/1PP2PPP/R1BQ1RK1 b kq - 2 8",
        "2r2rk1/pp3p2/1q2p1p1/3pP1Np/6n1/2BQ4/PPP2P2/3R1RK1 w - - 0 23",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
        "6k1/5ppp/8/8/8/8/1Q3PPP/6K1 w - - 0 1",
    };
    for (string fen : fens) {
        Game game = Game::fromFEN(fen);
        Game mirrored = Game::fromFEN(mirrorFEN(fen));
        int eval = staticEvaluation(game);
        int mirroredEval = staticEvaluation(mirrored);
        if (eval != mirroredEval) {
            cout << "Asymmetric eval: " << fen << " " << eval << " vs " << mirroredEval << endl;
        }
        assert(eval == mirroredEval);
    }
}

// The engine must find the same mate for either colour, in comparable time
void mirroredSearchTests() {
    string fen = "4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 1";
    vector<pair<string, string>> sides = {{fen, "f7e7"}, {mirrorFEN(fen), "f2e2"}};
    for (auto &[f, expected] : sides) {
        Transposition::table.clear();
        Game game = Game::fromFEN(f);
        auto result = Search::search(game, 10000);
        assert(result.eval.score == whiteMateIn(4)); // side to move mates in 4
        assert(moveString(result.eval.bestMove) == expected);
        cout << "Mate in 4 as " << (game.whiteToMove ? "white" : "black") << ": " << result.time << "ms" << endl;
    }
}

// Search must return a legal move whenever one exists, even in drawn positions
void searchAlwaysMovesTests() {
    vector<string> fens = {
        "8/8/4k3/4n3/8/4B3/4K3/8 w - - 0 1",   // KB vs KN
        "8/8/4k3/8/8/2N1N3/4K3/8 w - - 0 1",   // KNN vs K
        "8/8/4k3/8/8/4K3/8/8 w - - 0 1",       // KK
        "8/8/4k3/8/8/4K2R/8/8 w - - 100 80",   // 50-move clock reached
        "7k/8/8/8/8/8/r7/K1r5 w - - 0 1",      // a single legal move
    };
    for (string fen : fens) {
        Transposition::table.clear();
        Game game = Game::fromFEN(fen);
        auto moves = Movegen::getMoves(game);
        auto result = Search::search(game, 100);
        assert(find(moves.begin(), moves.end(), result.eval.bestMove) != moves.end());
        assert(result.eval.score > -CHECKMATE_THRESHOLD && result.eval.score < CHECKMATE_THRESHOLD);
    }
    // With a tiny budget the timer can fire before any root move finishes
    Game game = Game::fromFEN("2Q5/6RP/8/k3B3/4P3/5P1K/p7/8 w - - 1 57");
    auto moves = Movegen::getMoves(game);
    assert(find(moves.begin(), moves.end(), Search::search(game, 1).eval.bestMove) != moves.end());

    // No legal moves: checkmate and stalemate
    Game mated = Game::fromFEN("7k/6Q1/6K1/8/8/8/8/8 b - - 0 1");
    auto result = Search::search(mated, 100);
    assert(result.eval.bestMove == NO_MOVE && result.eval.score == -CHECKMATE);
    Game stalemate = Game::fromFEN("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
    result = Search::search(stalemate, 100);
    assert(result.eval.bestMove == NO_MOVE && result.eval.score == DRAW);
}

int main() {
    Masks::init();
    M42::init();
    Zobrist::init();

    Movegen::AllPromotions = true;

    auto start = chrono::high_resolution_clock::now();
    moveGenerationTests();
    moveApplicationTests();
    checkDetectionTests();
    perftTests();
    seeTests();
    zobristTests();
    regressionTests();
    invariantTests();
    evalSymmetryTests();
    mirroredSearchTests();
    searchAlwaysMovesTests();
    auto stop = chrono::high_resolution_clock::now();
    cout << "All tests passed in " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms!" << endl;
}