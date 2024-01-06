#pragma once
#include "../board/game.cpp"

// Evaluates if there is too little material to apply null move pruning
bool noNullMove(const Game &game) {
    // TODO: Make it better: zugzwang detection?
    if(game.piecePhase <= 8) return true;
    if (game.whiteToMove) {
        int pieces = countSetBits(game.board.WRook | game.board.WQueen | game.board.WKnight | game.board.WBishop);
        if (pieces <= 1) return true;
    } else {
        int pieces = countSetBits(game.board.BRook | game.board.BQueen | game.board.BKnight | game.board.BBishop);
        if (pieces <= 1) return true;
    }
    return false;
}

bool noDelta(const Game &game) {
    if (game.piecePhase <= 10) return true;
    int totalPiecesW = countSetBits(game.board.WKnight | game.board.WBishop | game.board.WRook | game.board.WQueen);
    if (totalPiecesW <= 3) return true;
    int totalPiecesB = countSetBits(game.board.BKnight | game.board.BBishop | game.board.BRook | game.board.BQueen);
    if (totalPiecesB <= 3) return true;
    return false;
}

bool isQuietMove(const u32 &move) {
    return Move::isQuiet(move);
}

int reduce(Game &game, const u32 &move, const int &see, const int &depth, const int &position, const int &totalMoves) {
    // Late move reduction: reduce more very bad moves?
    if (position > 3 && depth >= 3) {
        if (isQuietMove(move)) return 1;
        else if (Move::pieceCaptured(move)) {
            if (see < 100) return 1;
        }
    }
    return 0;
}

int moveExtension(const u32 &move, const int &depth, const int &see) {
    if (depth == 1) {
        if (Move::isCheck(move)) return 2;
        if (Move::isEvasion(move)) return 1;
    }
    if (depth < 5) {
        if (Move::pieceMoved(move) == PAWN) {
            int rank = Move::to(move) / 8;
            if (rank == 1 || rank == 6) return 2;
        }
    }
    return 0;
}