#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include "movegen.cpp"
#include "board.cpp"
#include "evaluation.cpp"
using namespace std;

int main() {
    M42::init();


    Game game = fromFEN("4k2r/1R3R2/p3p1pp/4b3/1BnNr3/8/P1P5/5K2 w - - 1 0");
    // Game game = fromFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    // printBoard(game);
    Evaluation eval = evaluate(game, 7);
    printPosition(game);
    cout << "Static eval: " << staticEvaluation(game) << endl;
    cout << "Eval: " << eval.score << endl;
    printEval(eval);
    reverse(eval.bestMoves.begin(), eval.bestMoves.end());
    // for (Move move : eval.bestMoves) {
    //     game = applyMove(game, move);
    //     printBoard(game);
    //     printPosition(game);
    // }

    // vector<Move> moves = getMoves(game);
    // for (Move move : moves) {
    //     cout << toAlgebraic(move.from) << "->" << toAlgebraic(move.to) << endl;
    // }
    // vector<Game> nextGames;
    // for (Move move : moves) nextGames.push_back(applyMove(game, move));
    // for (Game nextGame : nextGames) {
    //     cout << "--------------------" << endl;
    //     printBoard(nextGame);
    //     printPosition(nextGame);
    //     cout << "Static eval: " << staticEvaluation(nextGame) << endl;
    // }
}

// chess engine

// 1. board representation [x]
// 2. move generation [x]
// 3. move ordering []
// 4. search []
// 5. evaluation []