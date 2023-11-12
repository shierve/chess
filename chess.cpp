#include <iostream>
#include <string>
#include <vector>
#include "moves.cpp"
#include "board.cpp"
using namespace std;

int main() {
    M42::init();

    // Test
    GameState game = fromFEN("7k/8/8/8/8/8/P6P/R3K2R w KQ - 0 1");
    printPositionConsole(game);

    vector<Move> moves = getMoves(game);
    for (Move move : moves) {
        cout << toAlgebraic(move.from) << "->" << toAlgebraic(move.to) << endl;
    }
}

// chess engine

// 1. board representation [x]
// 2. move generation [x]
// 3. move ordering []
// 4. search []
// 5. evaluation []