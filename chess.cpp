#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>
#include "movegen.cpp"
#include "board.cpp"
#include "evaluation.cpp"
#include "print.cpp"
#include "play/play.cpp"
using namespace std;

void evalTest() {
    // Game::Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0");
    Game::Game game = Game::fromFEN("n1n5/PPPk4/8/8/8/8/4Kppp/5N1N b - - 0 1");

    // Game::Game game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    // Game game = fromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    // game = applyMove(game, Move(fromAlgebraic("e2"), fromAlgebraic("a6"), BISHOP, BISHOP, NO_PIECE, false));
    // printBoard(game);
    printPosition(game);

    auto start = chrono::high_resolution_clock::now();
    Evaluation eval = searchEval(game, 5);
    auto stop = chrono::high_resolution_clock::now();
    cout << "Static eval: " << staticEvaluation(game) << endl;
    printEval(eval);
    cout << "Execution time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
    // reverse(eval.bestMoves.begin(), eval.bestMoves.end());
    // for (Move move : eval.bestMoves) {
    //     game = applyMove(game, move);
    //     printBoard(game);
    //     printPosition(game);
    // }
}

void puzzleBenchmark() {
    // Solution: [M4] f7e7 e8d8 d4c6 d8c8 c6a7 c8d8 b7d7
    Game::Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0");
    printPosition(game);
    auto start = chrono::high_resolution_clock::now();
    Evaluation eval = searchEval(game, 8);
    auto stop = chrono::high_resolution_clock::now();
    printEval(eval);
    cout << "Execution time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
    // Before transposition tables: 35839ms | M1: 32293ms
    // Attacks only to last move: 11797ms | M1: 10169ms
}

void perftTest() {
    // Game game = fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Game::Game game = Game::fromFEN("n1n5/PPPk4/8/8/8/8/4Kppp/5N1N b - - 0 1");
    auto start = chrono::high_resolution_clock::now();
    int nodes = perft(game, 5);
    auto stop = chrono::high_resolution_clock::now();
    cout << "Nodes: " << nodes << endl;
    cout << "Execution time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
}

void play() {
    auto p1 = Play::EnginePlayer(6, true);
    auto p2 = Play::ConsolePlayer();
    Play::start(p1, p2, "8/5p2/8/8/8/6k1/2K3b1/7q b - - 0 58");
}

void test2() {
    // Game::Game g = Game::fromFEN("3q1bnr/3nk1pp/1BB5/8/P3pP2/3BPNPP/Q2p4/qNBQK3 b - - 0 188");
    Game::Game g = Game::fromFEN("8/5p2/8/8/8/K5k1/3q2b1/8 w - - 5 61");
    printBoard(g);
    auto moves = getMoves(g);
    printMoves(moves);
    // u32 move = getMoveFromString(g, "d2a2");
    // cout << "from: " << Move::from(move) << endl;
    // cout << "to: " << Move::to(move) << endl;
    // cout << "pieceMoved: " << Move::pieceMoved(move) << endl;
    // cout << "pieceCaptured: " << Move::pieceCaptured(move) << endl;
    // cout << "promotedTo: " << Move::promotedTo(move) << endl;
    // g = Move::apply(g, move);
    // printBoard(g);
}

int main() {
    M42::init();

    // evalTest();
    play();
    // test2();
    // puzzleBenchmark();
    // perftTest();
}
