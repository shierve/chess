#include "src/movegeneration/movegen.cpp"
#include "src/evaluation/evaluation.cpp"
#include "src/utils/print.cpp"
#include "src/tournament/play.cpp"
#include "src/tournament/players.cpp"
#include "src/search/search.cpp"
using namespace std;

void evalTest() {
    // Game game = Game::fromFEN("2r2rk1/1bqnbpp1/1p1ppn1p/pP6/N1P1P3/P2B1N1P/1B2QPP1/R2R2K1 b - - 0 1");
    Game game = Game::fromFEN("8/5kbQ/3q2p1/2p2b2/r3p3/4B3/5PPP/3R2K1 w - - 1 28");
    // Game game = Game::fromFEN("1r3rk1/p3q3/3p1p1p/5bp1/2BQP3/6B1/P1P3PP/R5K1 b - - 1 24");
    // game.makeMove(game.getMoveFromString("c3d4"));
    
    printBoard(game);
    printPosition(game);

    SearchResult res;
    auto start = chrono::high_resolution_clock::now();
    cout << "Static eval: " << staticEvaluation(game) << endl;
    for (int i = 1; i <= 14; i++) {
        Transposition::table.clear();
        res = Search::searchDepth(game, i);
        auto moves = Transposition::bestMoves(game);
        cout << i << ": ";
        printEval(res.eval, moves);
    }
    auto stop = chrono::high_resolution_clock::now();
    // auto moves = Transposition::bestMoves(game);
    // printEval(res.eval, moves);
    cout << "Execution time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
}

void evalTest2() {
    Game game = Game::fromFEN("1r3rk1/p3q3/3p1p1p/5bp1/2BQP3/6B1/P1P3PP/R5K1 b - - 1 24");
    // Game game = Game::fromFEN("1r3r2/p3q1k1/3p1pb1/6pp/2BQP3/2P3B1/P5PP/5RK1 w - - 0 27"); // -1
    // Game game = Game::fromFEN("1r3r2/p3q1k1/3p1Rb1/6pp/2BQP3/2P3B1/P5PP/6K1 b - - 0 27");

    printBoard(game);
    printPosition(game);

    SearchResult res;
    cout << "Static eval: " << staticEvaluation(game) << endl;
    Transposition::table.clear();
    res = Search::searchDepth(game, 6);
    // res = Search::searchDepth(game, 1);
    auto moves = Transposition::bestMoves(game);
    printEval(res.eval, moves);
    
}

void puzzleBenchmark() {
    // Transposition::table.clear();
    // Solution: [M4] f7e7 e8d8 d4c6 d8c8 c6a7 c8d8 b7d7
    // Game game = Game::fromFEN("6k1/3b3r/1p1p4/p1n2p2/1PPNpP1q/P3Q1p1/1R1RB1P1/5K2 b - - 0 1"); // M5
    Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0"); // M4
    // Game game = Game::fromFEN("5B2/6P1/1p6/8/1N6/kP6/2K5/8 w - - 0 1"); // M3 Not 4
    // Game game = Game::fromFEN("8/7K/8/8/8/8/R7/7k w - - 0 1"); // M8
    printPosition(game);
    auto start = chrono::high_resolution_clock::now();
    auto eval = Search::search(game, 20000);
    auto stop = chrono::high_resolution_clock::now();
    auto moves = Transposition::bestMoves(game);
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
    // Null-move pruning: 246ms
    // Futility pruning: 200ms
    // Delta pruning: 120ms
    // Better move ordering: 69ms
    // Better eval: 42ms
    // Better movegen: 20ms
    // Order nonseen checks high: 4ms
    // Check extension on evasion + check: 0ms
    // V10: 3ms
}

void play() {
    auto eng1 = EnginePlayer(1000, false, true);
    auto eng2 = EnginePlayer(1000, false, true);
    auto p2 = ConsolePlayer();
    string setup = START_POSITION;
    // string setup = "8/1k6/6R1/8/8/4K3/8/8 w - - 0 1";
    TimeControl t = TimeControl::min_sec(10, 0);
    Play::start(eng1, eng2, t, setup, true);
}

void searchTest() {
    Game game = Game::fromFEN("r2q1r1k/pb3p1p/2n1p2Q/5p2/8/3B2N1/PP3PPP/R3R1K1 w - - 0 1");
    printBoard(game);
    printPosition(game);

    auto start = chrono::high_resolution_clock::now();
    auto eval = Search::search(game, 1000);
    auto stop = chrono::high_resolution_clock::now();
    cout << endl;
    printEval(eval.eval, Transposition::bestMoves(game));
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

void tst() {
    cout << Lookup::kingRing<false>(63) << endl;
    // cout << M42::rook_attacks(19, 0) << endl;
    // auto game = Game::fromFEN("4k3/3pp3/4n3/8/B7/8/8/K3R3 b - - 0 1");
    // auto moves = Movegen::getMoves(game);
}

void staticTest() {
    Game game = Game::fromFEN("1r3r2/p5k1/3p1qb1/6pp/2BQP3/2P3B1/P5PP/6K1 w - - 0 28");
    auto eval = staticEvaluation(game);
    cout << "Static eval: " << eval << endl;
}

int main() {
    init(false);

    // evalTest();
    // evalTest2();
    puzzleBenchmark();
    // play();
    // tst();
    // cout << "----------" << endl;
    // searchTest();
    // staticTest();
}
