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


    Game game = fromFEN("6k1/pp4p1/2p5/2bp4/8/P5Pb/1P3rrP/2BRRN1K b - - 0 1");
    printBoard(game);
    Evaluation eval = evaluate(game, 5);
    printPosition(game);
    cout << "Static eval: " << staticEvaluation(game) << endl;
    cout << "Eval (depth 6): " << eval.score << endl;
    printEval(eval);
    reverse(eval.bestMoves.begin(), eval.bestMoves.end());
    for (Move move : eval.bestMoves) {
        game = applyMove(game, move);
        printBoard(game);
        // printPosition(game);
    }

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