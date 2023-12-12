#include "src/movegeneration/movegen.cpp"
#include "src/evaluation/evaluation.cpp"
#include "src/utils/print.cpp"
#include "src/utils/play.cpp"
#include "src/search/search.cpp"
using namespace std;

void evalTest() {
    // Game::Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0");
    // Game game = Game::fromFEN("r1bqk2r/pppp1ppp/2nbp3/8/1n2B3/2N1PQ2/PPPPNPPP/R1B2RK1 b kq - 9 7");
    Game game = Game::fromFEN("r1bqk2r/pppp1ppp/2nbp3/8/1n2B3/2N1PQ2/PPPPNPPP/R1B2RK1 b kq - 9 7");
    // Game::Game game = Game::fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    // Game game = fromFEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    // game.makeMove(Move::Move(fromAlgebraic("d4"), fromAlgebraic("c4"), ROOK, PAWN, NO_PIECE, false));
    
    printBoard(game);
    printPosition(game);

    Evaluation eval = Evaluation(0, NO_MOVE);
    auto start = chrono::high_resolution_clock::now();
    for (int i = 1; i <= 7; i++) {
        Transposition::table.clear();
        eval = Search::iterativeDeepening(game, i);
        cout << i << ": " << moveString(eval.bestMove) << endl;
    }
    auto stop = chrono::high_resolution_clock::now();
    cout << "Static eval: " << staticEvaluation(game.board, game.whiteToMove) << endl;
    auto moves = Transposition::bestMoves(game);
    cout << "eval" << endl;
    printEval(eval, moves);
    cout << "Execution time: " << chrono::duration_cast<chrono::milliseconds>(stop - start).count() << "ms" << endl;
}

void puzzleBenchmark() {
    // Transposition::table.clear();
    // Solution: [M4] f7e7 e8d8 d4c6 d8c8 c6a7 c8d8 b7d7
    // Game game = Game::fromFEN("6k1/3b3r/1p1p4/p1n2p2/1PPNpP1q/P3Q1p1/1R1RB1P1/5K2 b - - 0 1"); // M5
    Game game = Game::fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0"); // M4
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
    Game game = Game::fromFEN("r1b1k1nr/pppp1ppp/3bpn2/1B6/4P2q/P1NP3N/1PP2PPP/R1BQ1RK1 b kq - 2 8");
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

int main() {
    init(false);

    // evalTest();
    // puzzleBenchmark();
    play();
    // tst();
    // cout << "----------" << endl;
    // searchTest();
}
