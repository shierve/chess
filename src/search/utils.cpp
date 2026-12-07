#pragma once
#include "../board/game.cpp"

// Checks for a single repetition
bool isRepetition(const Game &g) {
    if (g.history.size() >= 2) {
        int repetitions = 0;
        int size = g.history.size();
        // the halfmove clock can exceed the history when the game started from a FEN
        for (int i = 2; i <= g.halfMoveClock && i <= size; i+=2) {
            if (g.history[size - i] == g.zobristHash) {
                return true;
            }
        }
    }
    return false;
}

// Checks for actual threefold repetition
bool isThreefoldRepetition(const Game &g) {
    if (g.history.size() >= 2) {
        int repetitions = 0;
        int size = g.history.size();
        for (int i = 2; i <= g.halfMoveClock && i <= size; i+=2) {
            if (g.history[size - i] == g.zobristHash) {
                repetitions++;
            }
        }
        if (repetitions >= 2) {
            return true;
        }
    }
    return false;
}

// Evaluates if there is too little material to apply null move pruning
bool noNullMove(const Game &game) {
    // TODO: Make it better: zugzwang detection?
    // if(game.piecePhase <= 8) return true;
    if (game.whiteToMove) {
        int pieces = countSetBits(game.board.WRook | game.board.WQueen | game.board.WKnight | game.board.WBishop);
        if (pieces < 1 || (pieces == 1 && !game.board.WPawn)) return true;
    } else {
        int pieces = countSetBits(game.board.BRook | game.board.BQueen | game.board.BKnight | game.board.BBishop);
        if (pieces < 1 || (pieces == 1 && !game.board.BPawn)) return true;
    }
    return false;
}

// Used in Qsearch to determine wether to apply delta pruning
bool isEndgame(const Game &game) {
    if (game.piecePhase <= 8) return true;
    int totalPiecesW = countSetBits(game.board.WKnight | game.board.WBishop | game.board.WRook | game.board.WQueen);
    if (totalPiecesW <= 2) return true;
    int totalPiecesB = countSetBits(game.board.BKnight | game.board.BBishop | game.board.BRook | game.board.BQueen);
    if (totalPiecesB <= 2) return true;
    return false;
}

// Assigns reduction to a move
int reduce(Game &game, const u32 &move, const int &see, const int &depth, const int &position, const int &totalMoves) {
    if (position > 3 && position < 7 && depth >= 3) {
        if (Move::isQuiet(move)) return 1;
        if (Move::pieceCaptured(move) and see < -100) return 1;
    }
    else if (position >= 7 && depth >= 3) {
        if (Move::isQuiet(move)) return depth / 3;
        if (Move::pieceCaptured(move) and see < -100) return depth / 3;
    }
    return 0;
}

// Assigns extension to a move
int moveExtension(const u32 &move, const int &depth, const int &see) {
    if (depth == 1) {
        if (Move::isCheck(move)) return 2; // Check extension (2 plies to find forced repetition draws)
        if (Move::isEvasion(move)) return 1;
    }
    if (depth <= 2) {
        // Extension for pawns close to promotion
        if (Move::pieceMoved(move) == PAWN) {
            int rank = Move::to(move) / 8;
            if (rank == 1 || rank == 6) return 1;
        }
    }
    return 0;
}

// Detects insufficient material
bool insufficientMaterial(const Board &board) {
    if (board.WPawn || board.BPawn) return false;
    if (board.WRook || board.BRook) return false;
    if (board.BQueen || board.WQueen) return false;
    if (board.WKnight && board.WBishop) return false;
    if (board.BKnight && board.BBishop) return false;
    int wBishops = countSetBits(board.WBishop);
    int bBishops = countSetBits(board.BBishop);
    if (wBishops > 1 || bBishops > 1) return false; // TODO Check if they are different color? very weird case -> implies promotion to bishop
    
    int wKnights = countSetBits(board.WKnight);
    int bKnights = countSetBits(board.BKnight);
    // 2 knights vs king + minor piece
    if (wKnights > 1 && (board.BBishop || board.BKnight)) return false;
    if (bKnights > 1 && (board.WBishop || board.WKnight)) return false;

    // 2+ knights
    if (wKnights > 2 || bKnights > 2) return false;

    return true; 
}
