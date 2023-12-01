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

template <bool white>
int winEval(const Board &board) {
    // TODO: add more winning endgames
    if constexpr (white) {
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

const int pawnPhase = 0;
const int knightPhase = 1;
const int bishopPhase = 1;
const int rookPhase = 2;
const int queenPhase = 4;
const int totalPhase = pawnPhase * 16 + knightPhase * 4 + bishopPhase * 4 + rookPhase * 4 + queenPhase * 2;

int staticEvaluation(const Board &board) {
    int phase = totalPhase;
    // phase -= countSetBits(board.WPawn | board.BPawn) * pawnPhase;
    phase -= countSetBits(board.WKnight | board.BKnight) * knightPhase;
    phase -= countSetBits(board.WBishop | board.BBishop) * bishopPhase;
    phase -= countSetBits(board.WRook | board.BRook) * rookPhase;
    phase -= countSetBits(board.WQueen | board.BQueen) * queenPhase;
    phase = (phase * 256 + (totalPhase / 2)) / totalPhase;

    int whiteBaseScore = 0;
    int blackBaseScore = 0;
    int whiteMobilityScore = 0;
    int blackMobilityScore = 0;
    int whitePawnScore = 0;
    int blackPawnScore = 0;

    u64 wKnight = board.WKnight;
    while (wKnight) {
        int square = pop_LSB(wKnight);
        whiteBaseScore += Lookup::whiteKnightValue(square);
        int moves = countSetBits(M42::knight_attacks(square));
        whiteMobilityScore += KNIGHT_MOBILITY * moves;
    }
    u64 wBishop = board.WBishop;
    while (wBishop) {
        int square = pop_LSB(wBishop);
        whiteBaseScore += Lookup::whiteBishopValue(square);
        int moves = countSetBits(M42::bishop_attacks(square, board.Occupied));
        whiteMobilityScore += BISHOP_MOBILITY * moves;
    }
    u64 wRook = board.WRook;
    while (wRook) {
        int square = pop_LSB(wRook);
        whiteBaseScore += Lookup::whiteRookValue(square);
        u64 squares = M42::rook_attacks(square, board.Occupied);
        int filemoves = countSetBits(squares & FILES[square % 8]);
        int rankmoves = countSetBits(squares & RANKS[square / 8]);
        whiteMobilityScore += filemoves * ROOK_MOBILITY_FILE;
        whiteMobilityScore += rankmoves * ROOK_MOBILITY_RANK;
        bool isOnOpenFile = (board.WPawn & FILES[square % 8]) == 0;
        if (isOnOpenFile) whiteMobilityScore += ROOK_ON_OPEN_FILE;
    }
    u64 wQueen = board.WQueen;
    while (wQueen) {
        int square = pop_LSB(wQueen);
        whiteBaseScore += Lookup::whiteQueenValue(square);
        int moves = countSetBits(M42::queen_attacks(square, board.Occupied));
        whiteMobilityScore += moves * QUEEN_MOBILITY;
    }

    if (whiteBaseScore < 200) {
        blackBaseScore += winEval<false>(board);
    }

    u64 bKnight = board.BKnight;
    while (bKnight) {
        int square = pop_LSB(bKnight);
        blackBaseScore += Lookup::blackKnightValue(square);
        int moves = countSetBits(M42::knight_attacks(square));
        blackMobilityScore += moves * KNIGHT_MOBILITY;
    }
    u64 bBishop = board.BBishop;
    while (bBishop) {
        int square = pop_LSB(bBishop);
        blackBaseScore += Lookup::blackBishopValue(square);
        int moves = countSetBits(M42::bishop_attacks(square, board.Occupied));
        blackMobilityScore += moves * BISHOP_MOBILITY;
    }
    u64 bRook = board.BRook;
    while (bRook) {
        int square = pop_LSB(bRook);
        blackBaseScore += Lookup::blackRookValue(square);
        u64 squares = M42::rook_attacks(square, board.Occupied);
        int rank = square / 8;
        int filemoves = countSetBits(squares & FILES[square % 8]);
        int rankmoves = countSetBits(squares & RANKS[rank]);
        blackMobilityScore += filemoves * ROOK_MOBILITY_FILE;
        blackMobilityScore += rankmoves * ROOK_MOBILITY_RANK;
        bool isOnOpenFile = (board.BPawn & FILES[square % 8]) == 0;
        if (isOnOpenFile) blackMobilityScore += ROOK_ON_OPEN_FILE;
    }
    u64 bQueen = board.BQueen;
    while (bQueen) {
        int square = pop_LSB(bQueen);
        blackBaseScore += Lookup::blackQueenValue(square);
        int moves = countSetBits(M42::queen_attacks(square, board.Occupied));
        blackMobilityScore += moves * QUEEN_MOBILITY;
    }

    if (blackBaseScore < 200) {
        whiteBaseScore += winEval<true>(board);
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
        wOpeningScore += Lookup::whitePawnValue<false>(square);
        wEndgameScore += Lookup::whitePawnValue<true>(square);
        // Pawn structure
        bool isPassed = Lookup::isPassedPawn<true>(square, board.BPawn);
        bool isIsolated = Lookup::isIsolatedPawn(square, board.WPawn);
        bool isDoubled = Lookup::isDoubledPawn<true>(square, board.WPawn);
        if (isPassed) {
            wOpeningScore += PASSED_PAWN_BONUS[square / 8];
            wEndgameScore += 20 + PASSED_PAWN_BONUS[square / 8];
        }
        if (isIsolated) whitePawnScore -= 15;
        if (isDoubled) whitePawnScore -= 10;
    }
    while (bPawn) {
        int square = pop_LSB(bPawn);
        bOpeningScore += Lookup::blackPawnValue<false>(square);
        bEndgameScore += Lookup::blackPawnValue<true>(square);
        // Pawn structure
        bool isPassed = Lookup::isPassedPawn<false>(square, board.WPawn);
        bool isIsolated = Lookup::isIsolatedPawn(square, board.BPawn);
        bool isDoubled = Lookup::isDoubledPawn<false>(square, board.BPawn);
        if (isPassed) {
            bOpeningScore += PASSED_PAWN_BONUS[7 - square / 8];
            bEndgameScore += 20 + PASSED_PAWN_BONUS[7 - square / 8];
        }
        if (isIsolated) blackPawnScore -= 15;
        if (isDoubled) blackPawnScore -= 15;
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

    int openingScore = (whiteBaseScore + whitePawnScore + whiteMobilityScore + wOpeningScore) - (blackBaseScore + blackPawnScore + blackMobilityScore + bOpeningScore);
    int endgameScore = (whiteBaseScore + whitePawnScore + whiteMobilityScore + wEndgameScore) - (blackBaseScore + blackPawnScore + blackMobilityScore + bEndgameScore);

    return ((openingScore * (256 - phase)) + (endgameScore * phase)) / 256;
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
