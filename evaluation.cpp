#pragma once
#include <iostream>
#include "board.cpp"
#include "moves.cpp"
using namespace std;

const int WHITE_WIN = 1000000000;
const int BLACK_WIN = -1000000000;

int evaluate(const Game &game, int depth, bool maximizingWhite) {
    if (depth == 0) {
        return 0; // TODO: static evaluation
    }
    auto moves = getMoves(game);
    if (moves.size() == 0) {
        if (isInCheck(game)) {
            return game.whiteToMove ? BLACK_WIN : WHITE_WIN;
        } else {
            return 0;
        }
    }

    int maxEval = maximizingWhite ? BLACK_WIN : WHITE_WIN;
    vector<Game> nextGames;
    for (Move move : moves) {
        nextGames.push_back(applyMove(game, move));
    }


}