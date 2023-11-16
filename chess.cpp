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
#include "zobrist/zobrist.cpp"
#include "zobrist/transpositiontable.cpp"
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
    // Transposition::table.clear();
    // Solution: [M4] f7e7 e8d8 d4c6 d8c8 c6a7 c8d8 b7d7
    Game::Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0");
    printPosition(game);
    auto start = chrono::high_resolution_clock::now();
    // Evaluation eval = searchEval(game, 8);
    Evaluation eval = iterativeDeepening(game, 8);
    auto stop = chrono::high_resolution_clock::now();
    auto moves = reconstructMoves(game);
    printEval(eval, moves);
    cout << "Execution time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
    // V0: 35839ms | M1: 32293ms
    // Attacks only to last move: 11797ms | M1: 10169ms
    // Better bb static evaluation: 28706ms
    // With zobrist (no tp tables): 29762ms | M1: 22138ms
    // With Transposition Tables: M1: 11416ms
    // With tp (not accessed): M1: 28240ms
    // Better onlycaptures eval: M1: 7413ms
    // Iterative deepening: M1: 1265ms
    // With 3-fold repetition: M1: 3555ms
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
    Play::start(p1, p1);
    // (d6vsd6) d2d4 d7d5 e2e3 g8f6 b1c3 e7e6 g1f3 f8b4 f1b5 b8d7 c1d2 e8g8 e1g1 f8e8 f1e1 b4c3 d2c3 f6e4 d1d3 c7c5 d4c5 e4c5 d3d4 f7f6 b5d7 c5d7 e3e4 d5e4 d4e4 d7b6 a2a3 e6e5 a1d1 d8c7 f3d4 c8d7 d4f5 d7f5 e4f5 b6a4 d1d7 c7c8 e1e5 a4c3 f5g4 c8d7 g4d7 e8e5 h2h3 c3e2 g1h1 a8b8 d7c7 e5e8 c7c4 g8h8 c4a4 a7a6 a4g4 h7h6 h1h2 b8c8 g4d7 e8d8 d7b7 c8c2 a3a4 e2d4 h2g1 a6a5 b7b6 d4c6 b2b3 c2c1 g1h2 c1c3 b6b5 d8d2 b5f5 c6e5 f5e6 d2f2 e6a6 c3c2 a6a8 h8h7 a8e4 e5g6 e4d5 c2d2 d5b7 f6f5 b7a8 g6f4 h2g3 f2f1 a8c6 f4e2 g3h2 d2d1 g2g4 f1f2 c6g2 f2g2 h2g2 f5g4 h3g4 e2d4 b3b4 a5b4 a4a5 d1a1 g2f2 b4b3 f2e3 b3b2 e3d4 b2b1=Q d4e3 a1a3 e3d4 b1b5 g4g5 a3d3 d4e4 h7g6 g5h6 b5f5
}

int main() {
    auto start = chrono::high_resolution_clock::now();
    M42::init();
    auto stop = chrono::high_resolution_clock::now();
    cout << "M43 init: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
    start = chrono::high_resolution_clock::now();
    Zobrist::init();
    stop = chrono::high_resolution_clock::now();
    cout << "Zobrist init: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl << endl;

    // evalTest();
    // play();
    puzzleBenchmark();
    // perftTest();
}
