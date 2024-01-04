#pragma once
#include "../board/game.cpp"

// Evaluates if there is too little material to apply null move pruning
bool noNullMove(const Game &game) {
    if(game.piecePhase <= 8) return true;
    if (game.whiteToMove) {
        int pieces = countSetBits(game.board.WRook | game.board.WQueen | game.board.WKnight | game.board.WBishop);
        if (pieces <= 2) return true;
    } else {
        int pieces = countSetBits(game.board.BRook | game.board.BQueen | game.board.BKnight | game.board.BBishop);
        if (pieces <= 2) return true;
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

bool isQuietMove(const u32 &move, const bool &white, const Board &board) {
    if (Move::pieceCaptured(move)) return false;
    if (Move::isCheck(move)) return false;
    if (Move::promotedTo(move)) return false;
    if (Move::isEvasion(move)) return false;
    return true;
}