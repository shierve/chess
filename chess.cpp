#include <iostream>
#include <string>
#include <vector>
#include "moves.cpp"
#include "board.cpp"
using namespace std;

int main() {
    M42::init();

    // Test
    Game game = fromFEN("r3k2r/8/8/8/8/8/P6P/R3K2R b KQkq - 0 1");
    printBoard(game);
    printPosition(game);

    vector<Move> moves = getMoves(game);
    // for (Move move : moves) {
    //     cout << toAlgebraic(move.from) << "->" << toAlgebraic(move.to) << endl;
    // }
    vector<Game> nextGames;
    for (Move move : moves) nextGames.push_back(applyMove(game, move));
    for (Game nextGame : nextGames) {
        // printBoard(nextGame);
        cout << "--------------------" << endl;
        printPosition(nextGame);
    }
}

// chess engine

// 1. board representation [x]
// 2. move generation [x]
// 3. move ordering []
// 4. search []
// 5. evaluation []