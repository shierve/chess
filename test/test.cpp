#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <algorithm>
#include "../movegen.cpp"
#include "../board.cpp"
#include "../zobrist/zobrist.cpp"
using namespace std;

u64 movenumber(u32 move) {
    return (Move::from(move) << 6) | Move::to(move);
}

u64 movenumber(u16 from, u16 to) {
    return (from << 6) | to;
}

u64 movenumber(string from_s, string to_s) {
    int from = fromAlgebraic(from_s);
    int to = fromAlgebraic(to_s);
    return (from << 6) | to;
}

vector<u64> getMoveNumbers(Game::Game g, bool debug = false) {
    vector<u32> moves = getMoves(g);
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

    // 50 move rule
    moves = getMoveNumbers(Game::fromFEN("7k/8/8/8/1R6/8/8/K7 w - - 100 100"));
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
}

void moveApplicationTests() {
    // Initial position
    string fen = getFEN(Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
    assert(fen == "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

    // Sicilian defense (1. e4 c5) (2. Nf3)
    Game::Game starting = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Game::Game afterE4 = Move::apply(starting, Move::Move(fromAlgebraic("e2"), fromAlgebraic("e4"), PAWN, NO_PIECE, NO_PIECE, false));
    Game::Game afterC5 = Move::apply(afterE4, Move::Move(fromAlgebraic("c7"), fromAlgebraic("c5"), PAWN, NO_PIECE, NO_PIECE, false));
    Game::Game afterNf3 = Move::apply(afterC5, Move::Move(fromAlgebraic("g1"), fromAlgebraic("f3"), KNIGHT, NO_PIECE, NO_PIECE, false));
    assert(getFEN(afterE4) == "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
    assert(getFEN(afterC5) == "rnbqkbnr/pp1ppppp/8/2p5/4P3/8/PPPP1PPP/RNBQKBNR w KQkq c6 0 2");
    assert(getFEN(afterNf3) == "rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2");

    // White castling
    Game::Game castling = Game::fromFEN("7k/8/8/8/8/8/P6P/R3K2R w KQ - 0 1");
    Game::Game afterWhiteCastleKingside = Move::apply(castling, Move::Move(fromAlgebraic("e1"), fromAlgebraic("g1"), KING, NO_PIECE, NO_PIECE, false));
    Game::Game afterWhiteCastleQueenside = Move::apply(castling, Move::Move(fromAlgebraic("e1"), fromAlgebraic("c1"), KING, NO_PIECE, NO_PIECE, false));
    assert(getFEN(afterWhiteCastleKingside) == "7k/8/8/8/8/8/P6P/R4RK1 b - - 1 1");
    assert(getFEN(afterWhiteCastleQueenside) == "7k/8/8/8/8/8/P6P/2KR3R b - - 1 1");

    // Black castling
    Game::Game castlingblack = Game::fromFEN("r3k2r/8/8/8/8/8/P6P/R3K2R b KQkq - 0 1");
    Game::Game afterBlackCastleKingside = Move::apply(castlingblack, Move::Move(fromAlgebraic("e8"), fromAlgebraic("g8"), KING, NO_PIECE, NO_PIECE, false));
    Game::Game afterBlackCastleQueenside = Move::apply(castlingblack, Move::Move(fromAlgebraic("e8"), fromAlgebraic("c8"), KING, NO_PIECE, NO_PIECE, false));
    assert(getFEN(afterBlackCastleKingside) == "r4rk1/8/8/8/8/8/P6P/R3K2R w KQ - 1 2");
    assert(getFEN(afterBlackCastleQueenside) == "2kr3r/8/8/8/8/8/P6P/R3K2R w KQ - 1 2");

    // En passant (white)
    Game::Game epw = Game::fromFEN("5k2/8/8/3pP2r/8/8/8/K7 w - d6 0 1");
    Game::Game afterEpw = Move::apply(epw, Move::Move(fromAlgebraic("e5"), fromAlgebraic("d6"), PAWN, PAWN, NO_PIECE, true));
    assert(getFEN(afterEpw) == "5k2/8/3P4/7r/8/8/8/K7 b - - 0 1");

    // En passant (black)
    Game::Game epb = Game::fromFEN("k6K/8/8/4p3/3pP2R/8/8/8 b - e3 0 1");
    Game::Game afterEpb = Move::apply(epb, Move::Move(fromAlgebraic("d4"), fromAlgebraic("e3"), PAWN, PAWN, NO_PIECE, true));
    assert(getFEN(afterEpb) == "k6K/8/8/4p3/7R/4p3/8/8 w - - 0 2");
}

void perftTests() {
    // Starting position
    Game::Game game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    assert(perft(game, 1) == 20);
    assert(perft(game, 5) == 4865609);

    // Kiwipete
    game = Game::fromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    assert(perft(game, 4) == 4085603);
    // assert(perft(game, 5) == 193690690);

    // Tests promotions
    game = Game::fromFEN("n1n5/PPPk4/8/8/8/8/4Kppp/5N1N b - - 0 1");
    assert(perft(game, 5) == 3605103);

    game = Game::fromFEN("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1");
    assert(perft(game, 5) == 674624);
}

void zobristTests() {
    Game::Game game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    u64 z1 = game.zobristHash;
    game = Move::apply(game, Move::Move(fromAlgebraic("g1"), fromAlgebraic("f3"), KNIGHT, NO_PIECE, NO_PIECE, false));
    game = Move::apply(game, Move::Move(fromAlgebraic("b8"), fromAlgebraic("a6"), KNIGHT, NO_PIECE, NO_PIECE, false));
    game = Move::apply(game, Move::Move(fromAlgebraic("f3"), fromAlgebraic("g1"), KNIGHT, NO_PIECE, NO_PIECE, false));
    game = Move::apply(game, Move::Move(fromAlgebraic("a6"), fromAlgebraic("b8"), KNIGHT, NO_PIECE, NO_PIECE, false));
    assert(z1 == game.zobristHash);

    game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    game = Move::apply(game, Move::Move(fromAlgebraic("g1"), fromAlgebraic("h3"), KNIGHT, NO_PIECE, NO_PIECE, false));
    game = Move::apply(game, Move::Move(fromAlgebraic("d7"), fromAlgebraic("d5"), PAWN, NO_PIECE, NO_PIECE, false));
    game = Move::apply(game, Move::Move(fromAlgebraic("e2"), fromAlgebraic("e4"), PAWN, NO_PIECE, NO_PIECE, false));
    game = Move::apply(game, Move::Move(fromAlgebraic("d5"), fromAlgebraic("e4"), PAWN, PAWN, NO_PIECE, false));
    game = Move::apply(game, Move::Move(fromAlgebraic("f1"), fromAlgebraic("d3"), BISHOP, NO_PIECE, NO_PIECE, false));
    game = Move::apply(game, Move::Move(fromAlgebraic("e4"), fromAlgebraic("d3"), PAWN, BISHOP, NO_PIECE, false));
    Game::Game g = Game::fromFEN(Game::getFEN(game));
    assert(game.zobristHash == g.zobristHash);

    // White castling
    game = Game::fromFEN("7k/8/8/8/8/8/P6P/R3K2R w KQ - 0 1");
    Game::Game g1 = Move::apply(game, Move::Move(fromAlgebraic("e1"), fromAlgebraic("g1"), KING, NO_PIECE, NO_PIECE, false));
    Game::Game g2 = Move::apply(game, Move::Move(fromAlgebraic("e1"), fromAlgebraic("c1"), KING, NO_PIECE, NO_PIECE, false));
    assert(g1.zobristHash == Game::fromFEN(Game::getFEN(g1)).zobristHash);
    assert(g2.zobristHash == Game::fromFEN(Game::getFEN(g2)).zobristHash);

    // Black castling
    game = Game::fromFEN("r3k2r/8/8/8/8/8/P6P/R3K2R b KQkq - 0 1");
    g1 = Move::apply(game, Move::Move(fromAlgebraic("e8"), fromAlgebraic("g8"), KING, NO_PIECE, NO_PIECE, false));
    g2 = Move::apply(game, Move::Move(fromAlgebraic("e8"), fromAlgebraic("c8"), KING, NO_PIECE, NO_PIECE, false));
    assert(g1.zobristHash == Game::fromFEN(Game::getFEN(g1)).zobristHash);
    assert(g2.zobristHash == Game::fromFEN(Game::getFEN(g2)).zobristHash);

    // En passant (white)
    game = Game::fromFEN("5k2/8/8/3pP2r/8/8/8/K7 w - d6 0 1");
    game = Move::apply(game, Move::Move(fromAlgebraic("e5"), fromAlgebraic("d6"), PAWN, PAWN, NO_PIECE, true));
    assert(game.zobristHash == Game::fromFEN(Game::getFEN(game)).zobristHash);

    // En passant (black)
    game = Game::fromFEN("k6K/8/8/4p3/3pP2R/8/8/8 b - e3 0 1");
    game = Move::apply(game, Move::Move(fromAlgebraic("d4"), fromAlgebraic("e3"), PAWN, PAWN, NO_PIECE, true));
    assert(game.zobristHash == Game::fromFEN(Game::getFEN(game)).zobristHash);
}

int main() {
    M42::init();
    Zobrist::init();

    auto start = chrono::high_resolution_clock::now();
    moveGenerationTests();
    moveApplicationTests();
    perftTests();
    zobristTests();
    auto stop = chrono::high_resolution_clock::now();

    cout << "All tests passed in " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms!" << endl;
}