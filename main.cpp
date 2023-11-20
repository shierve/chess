#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>
#include "src/movegen.cpp"
#include "src/board.cpp"
#include "src/evaluation.cpp"
#include "src/print.cpp"
#include "src/play/play.cpp"
#include "src/search.cpp"
using namespace std;

void evalTest() {
    // Game::Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0");
    Game game = Game::fromFEN("r2qkbnr/ppp1pppp/2n5/3p1b2/3P1B2/2N1P3/PPP2PPP/R2QKBNR b KQkq - 0 4");
    // Game::Game game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    // Game game = fromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    // game.makeMove(Move::Move(fromAlgebraic("f1"), fromAlgebraic("b5"), BISHOP, NO_PIECE, NO_PIECE, false));
    // printBoard(game);
    printPosition(game);

    auto start = chrono::high_resolution_clock::now();
    Evaluation eval = Search::iterativeDeepening(game, 1);
    cout << "1: " << moveString(eval.bestMove) << endl;
    eval = Search::iterativeDeepening(game, 2);
    cout << "2: " << moveString(eval.bestMove) << endl;
    eval = Search::iterativeDeepening(game, 3);
    cout << "3: " << moveString(eval.bestMove) << endl;
    eval = Search::iterativeDeepening(game, 4);
    cout << "4: " << moveString(eval.bestMove) << endl;
    eval = Search::iterativeDeepening(game, 5);
    cout << "5: " << moveString(eval.bestMove) << endl;
    eval = Search::iterativeDeepening(game, 6);
    cout << "6: " << moveString(eval.bestMove) << endl;
    // Evaluation eval = Search::searchEval<true>(game, 6);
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
    Evaluation eval = Search::iterativeDeepening(game, 8);
    auto stop = chrono::high_resolution_clock::now();
    auto moves = reconstructMoves(game);
    printEval(eval, moves);
    cout << "Execution time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
    // Benchmark times on M1:
    // V0: 32293ms
    // With zobrist (no tp tables): 22138ms
    // With tp (not accessed): 28240ms
    // With Transposition Tables: 11416ms
    // Better onlycaptures eval: 7413ms
    // Iterative deepening: 1265ms
    // With 3-fold repetition: 3555ms
    // With makeMove / unmakeMove: 853ms
    // make/unmake + allCaptures: 1182ms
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
    auto p1 = Play::EnginePlayer(1000, true);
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
    play();
    // puzzleBenchmark();
    // perftTest();
}
