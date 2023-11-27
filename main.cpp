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
#include "src/uci/uci.cpp"
using namespace std;

void evalTest() {
    // Game::Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0");
    Game game = Game::fromFEN("8/5kp1/1P2R3/3P4/2P2q2/1PK1p3/5p2/8 w - - 0 48");
    // Game::Game game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    // Game game = fromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    // game.makeMove(Move::Move(fromAlgebraic("d4"), fromAlgebraic("c4"), ROOK, PAWN, NO_PIECE, false));
    game.makeMove(Move::Move(fromAlgebraic("c4"), fromAlgebraic("c5"), PAWN, NO_PIECE, NO_PIECE, false));
    printBoard(game);
    printPosition(game);

    Evaluation eval = Evaluation(0, NO_MOVE);
    auto start = chrono::high_resolution_clock::now();
    for (int i = 1; i <= 10; i++) {
        Transposition::table.clear();
        eval = Search::iterativeDeepening(game, i);
        cout << i << ": " << moveString(eval.bestMove) << endl;
    }
    // eval = Search::iterativeDeepening(game, 7);
    // cout << "7: " << moveString(eval.bestMove) << endl;
    // Evaluation eval = Search::searchEval<true>(game, 6);
    auto stop = chrono::high_resolution_clock::now();
    cout << "Static eval: " << staticEvaluation(game.board) << endl;
    auto moves = reconstructMoves(game);
    cout << "eval" << endl;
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
    // Game game = Game::fromFEN("6k1/3b3r/1p1p4/p1n2p2/1PPNpP1q/P3Q1p1/1R1RB1P1/5K2 b - - 0 1"); // M5
    Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0"); // M4
    printPosition(game);
    auto start = chrono::high_resolution_clock::now();
    // Evaluation eval = searchEval(game, 8);
    // Evaluation eval = Search::iterativeDeepening(game, 8);
    auto eval = Search::search(game, 5000);
    auto stop = chrono::high_resolution_clock::now();
    auto moves = reconstructMoves(game);
    printEval(eval.eval, moves);
    cout << "Execution time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
    // Benchmark times on M1:
    // V0: 32293ms
    // With zobrist (no tp tables): 22138ms
    // With tp (not accessed): 28240ms
    // With Transposition Tables: 11416ms
    // Better onlycaptures eval: 7413ms
    // Iterative deepening: 1265ms
    // With 3-fold repetition: 3555ms
    // make/unmake moves: 1182ms
    // quiescence limit: 703ms
    // Better eval, move order: 2503ms -> Better king safety, slower for puzzle solving
    // Negamax: 1367ms
    // Killer heuristic: 543ms

    // (With findMate: 269ms)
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
    auto eng1 = Play::EnginePlayer(1000, true);
    auto eng2 = Play::EnginePlayer(1000, true);
    auto p2 = Play::ConsolePlayer();
    string setup = START_POSITION;
    // string setup = "8/1k6/6R1/8/8/4K3/8/8 w - - 0 1";
    Play::start(eng1, eng2, setup);
}

void searchTest() {
    Game game = Game::fromFEN("1k4r1/2p1b2p/4b1p1/pB2pp1N/4p3/P3B2P/1PP2PP1/3R2K1 w - - 0 22");
    printBoard(game);
    printPosition(game);

    auto start = chrono::high_resolution_clock::now();
    auto eval = Search::search(game, 2500);
    auto stop = chrono::high_resolution_clock::now();
    cout << "depth searched: " << eval.depth << endl;
    cout << "Execution time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
}

void init(bool verbose) {
    Masks::init();
    auto start = chrono::high_resolution_clock::now();
    M42::init();
    auto stop = chrono::high_resolution_clock::now();
    if (verbose) cout << "M43 init: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
    start = chrono::high_resolution_clock::now();
    Zobrist::init();
    stop = chrono::high_resolution_clock::now();
    if (verbose) cout << "Zobrist init: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl << endl;
}

void moveSortTest() {
    vector<u32> moves = {
        Move::Move(fromAlgebraic("a2"), fromAlgebraic("a3"), PAWN, NO_PIECE, NO_PIECE, false),
        Move::Move(fromAlgebraic("a2"), fromAlgebraic("b3"), PAWN, PAWN, NO_PIECE, false),
        Move::Move(fromAlgebraic("a7"), fromAlgebraic("a8"), PAWN, NO_PIECE, QUEEN, false),
        Move::Move(fromAlgebraic("a2"), fromAlgebraic("b3"), PAWN, ROOK, NO_PIECE, false),
        Move::Move(fromAlgebraic("a2"), fromAlgebraic("b3"), PAWN, KNIGHT, NO_PIECE, false),
        Move::Move(fromAlgebraic("a2"), fromAlgebraic("b3"), KNIGHT, BISHOP, NO_PIECE, false),
        Move::Move(fromAlgebraic("a2"), fromAlgebraic("b3"), BISHOP, KNIGHT, NO_PIECE, false),
        Move::Move(fromAlgebraic("a2"), fromAlgebraic("b3"), BISHOP, QUEEN, NO_PIECE, false),
        Move::Move(fromAlgebraic("a2"), fromAlgebraic("b3"), BISHOP, ROOK, NO_PIECE, false),
        Move::Move(fromAlgebraic("a2"), fromAlgebraic("b3"), PAWN, QUEEN, NO_PIECE, false),
    };
    orderMoves(moves, NO_SQUARE, NO_MOVE);
    for (u32 move : moves) {
        cout << Move::from(move) << Move::to(move) << ":" << pieceChar(Move::pieceMoved(move)) << "x" << pieceChar(Move::pieceCaptured(move)) << endl;
    }
}

void puzzleBenchmark2() {
    // Solution: [M4] f7e7 e8d8 d4c6 d8c8 c6a7 c8d8 b7d7
    // Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0");
    // Game game = Game::fromFEN("r6k/2qr4/6pb/Pb5P/1Pp1P2P/2P5/1Q2BK1N/2R2R2 b - - 2 41"); // M8
    Game game = Game::fromFEN("6k1/3b3r/1p1p4/p1n2p2/1PPNpP1q/P3Q1p1/1R1RB1P1/5K2 b - - 0 1"); // M5
    printPosition(game);
    auto start = chrono::high_resolution_clock::now();
    Evaluation eval = Search::findMate(game, 20);
    auto stop = chrono::high_resolution_clock::now();
    auto moves = reconstructMoves(game);
    printEval(eval, moves);
    cout << "Execution time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
}

int main() {
    init(false);

    // moveSortTest();
    // evalTest();
    puzzleBenchmark();
    cout << "----------" << endl;
    play();
    // searchTest();
    // puzzleBenchmark2();
    // perftTest();
}
