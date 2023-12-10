#pragma once
#include <thread>
#include <condition_variable>
#include <vector>
#include <algorithm>
#include "../board/board.cpp"
#include "../movegeneration/movegen.cpp"
#include "lookup.cpp"
#include "../board/game.cpp"
using namespace std;

struct Evaluation {
    int score;
    u32 bestMove;

    Evaluation(int score, u32 bestMove) : score(score), bestMove(bestMove) {}
};

template<bool isWhite>
int winEval(const Board &board) {
    // TODO: add more winning endgames
    if constexpr (isWhite) {
        if (board.BPawn) return 0;
        if (board.WQueen) return 1000;
        if (board.WRook) return 1000;
        return 0;
    } else {
        if (board.WPawn) return 0;
        if (board.BQueen) return 1000;
        if (board.BRook) return 1000;
        return 0;
    }
}

const int PASSED_PAWN_BONUS[8] = {0, 5, 10, 20, 35, 60, 130, 0};

const int KNIGHT_MOBILITY = 3;
const int BISHOP_MOBILITY = 3;
const int QUEEN_MOBILITY = 3;
const int ROOK_MOBILITY_FILE = 4;
const int ROOK_MOBILITY_RANK = 2;
const int ROOK_ON_OPEN_FILE = 10;
const int DOUBLED_ROOKS = 10;

const int pawnPhase = 0;
const int knightPhase = 1;
const int bishopPhase = 1;
const int rookPhase = 2;
const int queenPhase = 4;
const int totalPhase = pawnPhase * 16 + knightPhase * 4 + bishopPhase * 4 + rookPhase * 4 + queenPhase * 2;

int evalKnight(const Board &board, const u16 &square) {
    int moves = countSetBits(M42::knight_attacks(square));
    return KNIGHT_MOBILITY * moves; // Mobility score
}

int evalBishop(const Board &board, const u16 &square) {
    int moves = countSetBits(M42::bishop_attacks(square, board.Occupied));
    return BISHOP_MOBILITY * moves; // Mobility score
}

int evalRook(const Board &board, const u16 &square, const u64 &rooks, const u64 &pawns) {
    u64 squares = M42::rook_attacks(square, board.Occupied);
    int file = square % 8;
    int filemoves = countSetBits(squares & FILES[file]);
    int rankmoves = countSetBits(squares & RANKS[square / 8]);
    int score = filemoves * ROOK_MOBILITY_FILE;
    if (squares & rooks) score += DOUBLED_ROOKS;
    score += rankmoves * ROOK_MOBILITY_RANK;

    bool isOnSemiOpenFile = (pawns & FILES[file]) == 0;
    if (isOnSemiOpenFile) {
        score += ROOK_ON_OPEN_FILE;
        bool isOnOpenFile = ((board.WPawn | board.BPawn) & FILES[file]) == 0;
        if (isOnOpenFile) score += ROOK_ON_OPEN_FILE;
    }
    return score;
}

int evalQueen(const Board &board, const u16 &square) {
    int moves = countSetBits(M42::queen_attacks(square, board.Occupied));
    return QUEEN_MOBILITY * moves; // Mobility score
}

template <bool isWhite>
void evalPawn(
    const u64 &friendlyPawns, const u64 &enemyPawns,
    const u16 &square, const u64 &friendlyPawnsSee,
    const u64 &friendlyRooks, const u64 &occ,
    int &openingScore, int &endgameScore
) {
    if constexpr (isWhite) {
        openingScore += Lookup::whitePawnValue<false>(square);
        endgameScore += Lookup::whitePawnValue<true>(square);
    } else {
        openingScore += Lookup::blackPawnValue<false>(square);
        endgameScore += Lookup::blackPawnValue<true>(square);
    }
    // Pawn structure
    bool isPassed = Lookup::isPassedPawn<isWhite>(square, enemyPawns);
    bool isIsolated = Lookup::isIsolatedPawn(square, friendlyPawns);
    bool isDoubled = Lookup::isDoubledPawn<isWhite>(square, friendlyPawns);
    bool isDefended = get_bit(friendlyPawnsSee, square);
    if (isPassed) {
        int i = isWhite ? square / 8 : 7 - square / 8;
        openingScore += PASSED_PAWN_BONUS[i];
        endgameScore += 20 + PASSED_PAWN_BONUS[i];
        u64 defendingRooks = friendlyRooks & M42::rook_attacks(square, occ);
        while (defendingRooks) {
            int rookSquare = pop_LSB(defendingRooks);
            int rookRank = rookSquare / 8;
            int pawnRank = square / 8;
            if (isWhite) {
                if (rookRank < pawnRank) {
                    openingScore += 10;
                    endgameScore += 25;
                }
            } else {
                if (rookRank > pawnRank) {
                    openingScore += 10;
                    endgameScore += 25;
                }
            }
        }

        if (isDefended) {
            openingScore += 10;
            endgameScore += 20;
        }
    }
    if (isIsolated) {
        openingScore -= 15;
        endgameScore -= 10;
    }
    if (isDoubled) {
        openingScore -= 10;
        endgameScore -= 15;
    }
    if (isDefended) {
        openingScore += 5;
        endgameScore += 5;
    }
}

int staticEvaluation(const Board &board, const bool &white) {
    int phase = totalPhase;
    // phase -= countSetBits(board.WPawn | board.BPawn) * pawnPhase;
    phase -= countSetBits(board.WKnight | board.BKnight) * knightPhase;
    phase -= countSetBits(board.WBishop | board.BBishop) * bishopPhase;
    phase -= countSetBits(board.WRook | board.BRook) * rookPhase;
    phase -= countSetBits(board.WQueen | board.BQueen) * queenPhase;
    phase = (phase * 256 + (totalPhase / 2)) / totalPhase;

    u64 whitePawnsSee = pawnSees(true, board.WPawn);
    u64 blackPawnsSee = pawnSees(false, board.BPawn);

    int whitePieceScore = 0;
    int blackPieceScore = 0;

    u64 wKnight = board.WKnight;
    while (wKnight) {
        int square = pop_LSB(wKnight);
        whitePieceScore += Lookup::whiteKnightValue(square);
        whitePieceScore += evalKnight(board, square);
    }
    u64 wBishop = board.WBishop;
    while (wBishop) {
        int square = pop_LSB(wBishop);
        whitePieceScore += Lookup::whiteBishopValue(square);
        whitePieceScore += evalBishop(board, square);
    }
    u64 wRook = board.WRook;
    while (wRook) {
        int square = pop_LSB(wRook);
        whitePieceScore += Lookup::whiteRookValue(square);
        whitePieceScore += evalRook(board, square, wRook, board.WPawn);
    }
    u64 wQueen = board.WQueen;
    while (wQueen) {
        int square = pop_LSB(wQueen);
        whitePieceScore += Lookup::whiteQueenValue(square);
        whitePieceScore += evalQueen(board, square);
    }

    if (whitePieceScore < 200) {
        blackPieceScore += winEval<false>(board);
    }

    u64 bKnight = board.BKnight;
    while (bKnight) {
        int square = pop_LSB(bKnight);
        blackPieceScore += Lookup::blackKnightValue(square);
        blackPieceScore += evalKnight(board, square);
    }
    u64 bBishop = board.BBishop;
    while (bBishop) {
        int square = pop_LSB(bBishop);
        blackPieceScore += Lookup::blackBishopValue(square);
        blackPieceScore += evalBishop(board, square);
    }
    u64 bRook = board.BRook;
    while (bRook) {
        int square = pop_LSB(bRook);
        blackPieceScore += Lookup::blackRookValue(square);
        blackPieceScore += evalRook(board, square, bRook, board.BPawn);
    }
    u64 bQueen = board.BQueen;
    while (bQueen) {
        int square = pop_LSB(bQueen);
        blackPieceScore += Lookup::blackQueenValue(square);
        blackPieceScore += evalQueen(board, square);
    }

    if (blackPieceScore < 200) {
        whitePieceScore += winEval<true>(board);
    }

    u64 wPawn = board.WPawn;
    u64 bPawn = board.BPawn;
    u64 pawns = wPawn | bPawn;

    int wOpeningScore = 0;
    int wEndgameScore = 0;
    int bOpeningScore = 0;
    int bEndgameScore = 0;
    while (wPawn) {
        int square = pop_LSB(wPawn);
        evalPawn<true>(board.WPawn, board.BPawn, square, whitePawnsSee, board.WRook, board.Occupied, wOpeningScore, wEndgameScore);
    }
    while (bPawn) {
        int square = pop_LSB(bPawn);
        evalPawn<false>(board.BPawn, board.WPawn, square, blackPawnsSee, board.BRook, board.Occupied, bOpeningScore, bEndgameScore);
    }

    {
        int whiteKingSquare = get_LSB(board.WKing);
        wOpeningScore += Lookup::whiteKingValue<false>(whiteKingSquare);
        wEndgameScore += Lookup::whiteKingValue<true>(whiteKingSquare);
        int blackKingSquare = get_LSB(board.BKing);
        bOpeningScore += Lookup::blackKingValue<false>(blackKingSquare);
        bEndgameScore += Lookup::blackKingValue<true>(blackKingSquare);

        // King safety

        // Pawn shield, open files
        int whiteKingShield = 0;
        int blackKingShield = 0;
        whiteKingShield += Lookup::pawnsShield<true>(whiteKingSquare, board.WPawn) * 20;
        blackKingShield += Lookup::pawnsShield<false>(blackKingSquare, board.BPawn) * 20;
        whiteKingShield -= Lookup::openFilesAround(whiteKingSquare, board.WPawn) * 45;
        blackKingShield -= Lookup::openFilesAround(blackKingSquare, board.BPawn) * 45;

        wOpeningScore += whiteKingShield;
        bOpeningScore += blackKingShield;
    }

    int openingScore = (whitePieceScore + wOpeningScore) - (blackPieceScore + bOpeningScore);
    int endgameScore = (whitePieceScore + wEndgameScore) - (blackPieceScore + bEndgameScore);

    int s = ((openingScore * (256 - phase)) + (endgameScore * phase)) / 256;
    return white ? s : -s;
}

bool insufficientMaterial(const Board &board) {
    if (board.WPawn || board.BPawn) return false;
    if (board.WRook || board.BRook) return false;
    if (board.BQueen || board.WQueen) return false;
    if (board.WKnight && board.WBishop) return false;
    if (board.BKnight && board.BBishop) return false;
    int wBishops = countSetBits(board.WBishop);
    int bBishops = countSetBits(board.BBishop);
    if (wBishops > 1 || bBishops > 1) return false; // Check if they are different color? very weird case -> requires promoting to bishop
    
    int wKnights = countSetBits(board.WKnight);
    int bKnights = countSetBits(board.BKnight);
    // 2 knights vs king + minor piece
    if (wKnights > 1 && (board.BBishop || board.BKnight)) return false;
    if (bKnights > 1 && (board.WBishop || board.WKnight)) return false;

    // 2+ knights
    if (wKnights > 2 || bKnights > 2) return false;

    return true; 
}

// Evaluates if there is too little material to apply null move pruning
bool noNullMove(const Board &board, const bool &white) {
    if (white) {
        int totalPieces = countSetBits(board.WKnight | board.WBishop | board.WRook | board.WQueen);
        if (totalPieces <= 2) return true;
        return false;
    } else {
        int totalPieces = countSetBits(board.BKnight | board.BBishop | board.BRook | board.BQueen);
        if (totalPieces <= 2) return true;
        return false;
    }
}

bool noDelta(const Board &board) {
    int totalPiecesW = countSetBits(board.WKnight | board.WBishop | board.WRook | board.WQueen);
    int totalPiecesB = countSetBits(board.BKnight | board.BBishop | board.BRook | board.BQueen);
    if (totalPiecesW <= 3) return true;
    if (totalPiecesB <= 3) return true;
    return false;
}

bool isQuietMove(const u32 &move, const bool &white, const Board &board) {
    u16 pieceMoved = Move::pieceMoved(move);
    u16 pieceCaptured = Move::pieceCaptured(move);
    if (pieceCaptured) return false;
    if (pieceMoved == PAWN) {
        if (Move::promotedTo(move) != NO_PIECE) return false;
        u16 to = Move::to(move);
        if (pawnCaptures(white, to, board.BKing)) return false;
        return true;
    }
    if (pieceMoved == KNIGHT) {
        u16 to = Move::to(move);
        if (M42::knight_attacks(to) & board.BKing) return false;
        return true;
    }
    if (pieceMoved == BISHOP) {
        u16 to = Move::to(move);
        if (M42::bishop_attacks(to, board.Occupied) & board.BKing) return false;
        return true;
    }
    if (pieceMoved == ROOK) {
        u16 to = Move::to(move);
        if (M42::rook_attacks(to, board.Occupied) & board.BKing) return false;
        return true;
    }
    if (pieceMoved == QUEEN) {
        u16 to = Move::to(move);
        if (M42::queen_attacks(to, board.Occupied) & board.BKing) return false;
        return true;
    }
    return true;
}
