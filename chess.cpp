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
    Game game = Game::fromFEN("r1bq2r1/b4pk1/p1pp1p2/1p2pP2/1P2P1PB/3P4/1PPQ2P1/R3K2R w - - 0 1");

    // Game::Game game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    // Game game = fromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    // game = applyMove(game, Move(fromAlgebraic("e2"), fromAlgebraic("a6"), BISHOP, BISHOP, NO_PIECE, false));
    // printBoard(game);
    printPosition(game);

    auto start = chrono::high_resolution_clock::now();
    Evaluation eval = iterativeDeepening(game, 6);
    auto stop = chrono::high_resolution_clock::now();
    cout << "Static eval: " << staticEvaluation(game.board) << endl;
    auto moves = reconstructMoves(game);
    printEval(eval, moves);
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
    Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0");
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
    // With makeMove / unmakeMove: M1: 853ms
}

void perftTest() {
    // Game game = fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    Game game = Game::fromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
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
