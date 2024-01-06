#pragma once
#include <thread>
#include <condition_variable>
#include <vector>
#include <algorithm>
#include "../board/board.cpp"
#include "../movegeneration/movegen.cpp"
#include "lookup.cpp"
#include "../board/game.cpp"
#include "../board/zobrist/transpositiontable.cpp"
#include "see.cpp"
using namespace std;

struct Evaluation {
    int score;
    u32 bestMove;

    Evaluation(int score, u32 bestMove) : score(score), bestMove(bestMove) {}
    Evaluation() : score(NO_EVAL), bestMove(NO_MOVE) {}

    Evaluation operator-() {
        score = -score;
        return *this;
    }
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

const int kingAttackersWeights[7] = {0, 0, 20, 20, 40, 80, 0};
const int kingAttackTable[9] = {0, 0, 50, 75, 88, 94, 97, 99, 99};

// BONUS
const S PASSED_PAWN_BONUS[8] = {S(0), S(10), S(20, 25), S(40, 45), S(60, 70), S(90, 100), S(100, 130), S(0)};
const S PASSED_STOP_CONTROL[8] = {S(0), S(5), S(5), S(10), S(20), S(50), S(300), S(0)};
const S KNIGHT_MOBILITY = S(2);
const S BISHOP_MOBILITY = S(3, 2);
const S QUEEN_MOBILITY = S(1);
const S ROOK_MOBILITY_FILE = S(3, 2);
const S ROOK_MOBILITY_RANK = S(2);
const S ROOK_ON_SOPEN_FILE = S(5, 2);
const S ROOK_ON_OPEN_FILE = S(10, 2);
const S DOUBLED_ROOKS = S(10);
const S ROOK_BEHIND_PASSED = S(10, 20);
const S KING_PAWN_SHIELD = S(15, 3);
const S DEFENDED_PAWN = S(5, 10);
const S PAWN_DEFENDED_PIECE = S(5, 20);
const S BISHOP_PAIR = S(10, 20);

// PENALTIES
const S OPEN_FILES_AROUND_KING[] = {0, S(-20, -5), S(-45, -10), S(-100, -15)};
const S ISOLATED_PAWN = S(-15, -10);
const S DOUBLED_PAWN = S(-10, -30);
const S KING_WEAK_SQUARE = S(-40, -15);
const S KNIGHT_PAIR = S(-10, -20);

S evalKnight(const Board &board, const u16 &square, u64 (&attacked)[7], u64 &doubleAttacked, int &kingAttackers, int &kingAttackersWeight, const u64 &enemyKingRing) {
    u64 attacks = M42::knight_attacks(square);
    attacked[KNIGHT] |= attacks;
    doubleAttacked |= attacked[0] & attacks;
    attacked[0] |= attacks;
    int moves = countSetBits(attacks);
    if (countSetBits(attacks & enemyKingRing)) {
        kingAttackers++;
        kingAttackersWeight += kingAttackersWeights[KNIGHT];
    }
    return KNIGHT_MOBILITY * moves;
}

template <bool isWhite>
S evalBishop(const Board &board, const u16 &square, u64 (&attacked)[7], u64 &doubleAttacked, int &kingAttackers, int &kingAttackersWeight, const u64 &enemyKingRing) {
    u64 attacks = M42::bishop_attacks(square, board.Occupied ^ (isWhite ? board.WQueen : board.BQueen));
    attacked[BISHOP] |= attacks;
    doubleAttacked |= attacked[0] & attacks;
    attacked[0] |= attacks;
    int moves = countSetBits(attacks);
    if (countSetBits(attacks & enemyKingRing)) {
        kingAttackers++;
        kingAttackersWeight += kingAttackersWeights[KNIGHT];
    }
    return BISHOP_MOBILITY * moves;
}

template <bool isWhite>
S evalRook(const Board &board, const u16 &square, const u64 &rooks, const u64 &pawns, u64 (&attacked)[7], u64 &doubleAttacked, int &kingAttackers, int &kingAttackersWeight, const u64 &enemyKingRing) {
    u64 takeOut = isWhite ? board.WQueen | board.WRook : board.BQueen | board.BRook;
    u64 attacks = M42::rook_attacks(square, board.Occupied ^ takeOut);
    attacked[ROOK] |= attacks;
    doubleAttacked |= attacked[0] & attacks;
    attacked[0] |= attacks;
    int file = square % 8;
    int filemoves = countSetBits(attacks & FILES[file]);
    int rankmoves = countSetBits(attacks & RANKS[square / 8]);
    S score = ROOK_MOBILITY_FILE * filemoves;
    if (attacks & rooks) score += DOUBLED_ROOKS;
    score += ROOK_MOBILITY_RANK * rankmoves;
    if (countSetBits(attacks & enemyKingRing)) {
        kingAttackers++;
        kingAttackersWeight += kingAttackersWeights[KNIGHT];
    }

    bool isOnSemiOpenFile = (pawns & FILES[file]) == 0;
    if (isOnSemiOpenFile) {
        bool isOnOpenFile = ((board.WPawn | board.BPawn) & FILES[file]) == 0;
        if (isOnOpenFile) score += ROOK_ON_OPEN_FILE;
        else score += ROOK_ON_SOPEN_FILE;
    }
    return score;
}

template <bool isWhite>
S evalQueen(const Board &board, const u16 &square, u64 (&attacked)[7], u64 &doubleAttacked, int &kingAttackers, int &kingAttackersWeight, const u64 &enemyKingRing) {
    u64 attacks = M42::bishop_attacks(square, board.Occupied ^ (isWhite ? board.WBishop : board.BBishop));
    attacks |= M42::rook_attacks(square, board.Occupied ^ (isWhite ? board.WRook : board.BRook));
    attacked[QUEEN] |= attacks;
    doubleAttacked |= attacked[0] & attacks;
    attacked[0] |= attacks;
    int moves = countSetBits(M42::queen_attacks(square, board.Occupied));
    if (countSetBits(attacks & enemyKingRing)) {
        kingAttackers++;
        kingAttackersWeight += kingAttackersWeights[KNIGHT];
    }
    return QUEEN_MOBILITY * moves;
}

template <bool isWhite>
S passedPawnEval(Game &game, const u16 &square, const u64 &friendlyRooks) {
    int pawnRank = square / 8;
    int i = isWhite ? pawnRank : 7 - square / 8;
    S score = PASSED_PAWN_BONUS[i];
    u64 defendingRooks = friendlyRooks & M42::rook_attacks(square, game.board.Occupied);
    while (defendingRooks) {
        int rookSquare = pop_LSB(defendingRooks);
        int rookRank = rookSquare / 8;
        if (isWhite) {
            if (rookRank < pawnRank) score += ROOK_BEHIND_PASSED;
        } else {
            if (rookRank > pawnRank) score += ROOK_BEHIND_PASSED;
        }
    }
    // SEE pawn advance if not stopped (if turn to move)
    // u16 stopSquare = isWhite ? square + 8 : square - 8;
    // if (isWhite == game.whiteToMove) {
    //     if (isWhite) {
    //         if (!game.board.Occupied & SQUARE_BB[stopSquare]) {
    //             int see = SEE::moveSee(game, Move::Move(square, stopSquare, PAWN, NO_PIECE, NO_PIECE, false, false, false));
    //             if (see >= 0) {
    //                 score += PASSED_STOP_CONTROL[i];
    //             }
    //         }
    //     } else {
    //         if (!game.board.Occupied & SQUARE_BB[stopSquare]) {
    //             int see = SEE::moveSee(game, Move::Move(square, stopSquare, PAWN, NO_PIECE, NO_PIECE, false, false, false));
    //             if (see >= 0) {
    //                 score += PASSED_STOP_CONTROL[i];
    //             }
    //         }
    //     }
    // } else {
    //     // Control of stop square (crashes engine??)
    //     // int see = SEE::squareSee(game, stopSquare);
    //     // if (see < 0) {
    //     //     score -= PASSED_STOP_CONTROL[i] / 2;
    //     // }
    // }
    // TODO: square rule if only enemy king defender
    return score;
}

template <bool isWhite>
S evalPawn(
    Game& game,
    const u64 &friendlyPawns, const u64 &enemyPawns,
    const u16 &square, const u64 &friendlyPawnsSee,
    const u64 &friendlyRooks, const u64 &occ
) {
    S score = S(0);
    // Pawn structure
    bool isPassed = Lookup::isPassedPawn<isWhite>(square, enemyPawns);
    bool isIsolated = Lookup::isIsolatedPawn(square, friendlyPawns);
    bool isDoubled = Lookup::isDoubledPawn<isWhite>(square, friendlyPawns);
    bool isDefended = get_bit(friendlyPawnsSee, square);
    bool isSideBySide = get_bit(friendlyPawnsSee, square + (isWhite ? 8 : -8));
    if (isPassed) {
        score += passedPawnEval<isWhite>(game, square, friendlyRooks);
    }
    if (isIsolated) score += ISOLATED_PAWN;
    if (isDoubled) score += DOUBLED_PAWN;
    if (isDefended || isSideBySide) score += DEFENDED_PAWN; // defended or side by side?

    return score;
}

int staticEvaluation(Game &g) {
    auto tt = Transposition::evalTable.getEntry(g.zobristHash);
    if (tt != nullptr) return tt->score;

    u64 whitePawnsSee = pawnSees(true, g.board.WPawn);
    u64 blackPawnsSee = pawnSees(false, g.board.BPawn);

    int whiteKingAttackersWeight = 0;
    int blackKingAttackersWeight = 0;
    int whiteKingAttackers = 0;
    int blackKingAttackers = 0;
    int whiteKingSquare = get_LSB(g.board.WKing);
    int blackKingSquare = get_LSB(g.board.BKing);
    u64 whiteKingRing = Lookup::kingRing<true>(whiteKingSquare);
    u64 blackKingRing = Lookup::kingRing<false>(blackKingSquare);
    u64 attackedByWhite[7] = {whitePawnsSee, whitePawnsSee, 0, 0, 0, 0, 0};
    u64 attackedByBlack[7] = {blackPawnsSee, blackPawnsSee, 0, 0, 0, 0, 0};
    u64 doubleAttackedByWhite = 0;
    u64 doubleAttackedByBlack = 0;

    S whitePieceScore = S(0);
    S blackPieceScore = S(0);
    S whiteScore = S(0);
    S blackScore = S(0);

    u64 wKnight = g.board.WKnight;
    if (countSetBits(wKnight) > 1) whitePieceScore += KNIGHT_PAIR;
    while (wKnight) {
        int square = pop_LSB(wKnight);
        whitePieceScore += Lookup::whiteKnightValue(square);
        if (SQUARE_BB[square] & whitePawnsSee) whiteScore += PAWN_DEFENDED_PIECE;
        whiteScore += evalKnight(g.board, square, attackedByWhite, doubleAttackedByWhite, blackKingAttackers, blackKingAttackersWeight, blackKingRing);
    }
    u64 wBishop = g.board.WBishop;
    if (countSetBits(wBishop) > 1) whitePieceScore += BISHOP_PAIR;
    while (wBishop) {
        int square = pop_LSB(wBishop);
        whitePieceScore += Lookup::whiteBishopValue(square);
        if (SQUARE_BB[square] & whitePawnsSee) whiteScore += PAWN_DEFENDED_PIECE;
        whiteScore += evalBishop<true>(g.board, square, attackedByWhite, doubleAttackedByWhite, blackKingAttackers, blackKingAttackersWeight, blackKingRing);
    }
    u64 wRook = g.board.WRook;
    while (wRook) {
        int square = pop_LSB(wRook);
        whitePieceScore += Lookup::whiteRookValue(square);
        whiteScore += evalRook<true>(g.board, square, wRook, g.board.WPawn, attackedByWhite, doubleAttackedByWhite, blackKingAttackers, blackKingAttackersWeight, blackKingRing);
    }
    u64 wQueen = g.board.WQueen;
    while (wQueen) {
        int square = pop_LSB(wQueen);
        whitePieceScore += Lookup::whiteQueenValue(square);
        whiteScore += evalQueen<true>(g.board, square, attackedByWhite, doubleAttackedByWhite, blackKingAttackers, blackKingAttackersWeight, blackKingRing);
    }

    if (whitePieceScore.opening < 200) {
        blackScore += winEval<false>(g.board);
    }

    u64 bKnight = g.board.BKnight;
    if (countSetBits(bKnight) > 1) blackPieceScore += KNIGHT_PAIR;
    while (bKnight) {
        int square = pop_LSB(bKnight);
        blackPieceScore += Lookup::blackKnightValue(square);
        if (SQUARE_BB[square] & blackPawnsSee) blackScore += PAWN_DEFENDED_PIECE;
        blackScore += evalKnight(g.board, square, attackedByBlack, doubleAttackedByBlack, whiteKingAttackers, whiteKingAttackersWeight, whiteKingRing);
    }
    u64 bBishop = g.board.BBishop;
    if (countSetBits(bBishop) > 1) blackPieceScore += BISHOP_PAIR;
    while (bBishop) {
        int square = pop_LSB(bBishop);
        blackPieceScore += Lookup::blackBishopValue(square);
        if (SQUARE_BB[square] & blackPawnsSee) blackScore += PAWN_DEFENDED_PIECE;
        blackScore += evalBishop<false>(g.board, square, attackedByBlack, doubleAttackedByBlack, whiteKingAttackers, whiteKingAttackersWeight, whiteKingRing);
    }
    u64 bRook = g.board.BRook;
    while (bRook) {
        int square = pop_LSB(bRook);
        blackPieceScore += Lookup::blackRookValue(square);
        blackScore += evalRook<false>(g.board, square, bRook, g.board.BPawn, attackedByBlack, doubleAttackedByBlack, whiteKingAttackers, whiteKingAttackersWeight, whiteKingRing);
    }
    u64 bQueen = g.board.BQueen;
    while (bQueen) {
        int square = pop_LSB(bQueen);
        blackPieceScore += Lookup::blackQueenValue(square);
        blackScore += evalQueen<false>(g.board, square, attackedByBlack, doubleAttackedByBlack, whiteKingAttackers, whiteKingAttackersWeight, whiteKingRing);
    }

    if (blackPieceScore.opening < 200) {
        whiteScore += winEval<true>(g.board);
    }

    u64 wPawn = g.board.WPawn;
    u64 bPawn = g.board.BPawn;
    u64 pawns = wPawn | bPawn;

    while (wPawn) {
        int square = pop_LSB(wPawn);
        whitePieceScore += Lookup::whitePawnValue(square);
        whiteScore += evalPawn<true>(g, g.board.WPawn, g.board.BPawn, square, whitePawnsSee, g.board.WRook, g.board.Occupied);
    }
    while (bPawn) {
        int square = pop_LSB(bPawn);
        blackPieceScore += Lookup::blackPawnValue(square);
        blackScore += evalPawn<false>(g, g.board.BPawn, g.board.WPawn, square, blackPawnsSee, g.board.BRook, g.board.Occupied);
    }

    {
        whiteScore += Lookup::whiteKingValue(whiteKingSquare);
        blackScore += Lookup::blackKingValue(blackKingSquare);
        attackedByWhite[KING] |= M42::king_attacks(whiteKingSquare);
        doubleAttackedByWhite |= attackedByWhite[0] & attackedByWhite[KING];
        attackedByBlack[KING] |= M42::king_attacks(blackKingSquare);
        doubleAttackedByBlack |= attackedByBlack[0] & attackedByBlack[KING];
        
        u64 whiteWeak =
            attackedByBlack[0]
            & ~doubleAttackedByWhite
            & attackedByWhite[QUEEN] | attackedByWhite[KING] | ~attackedByWhite[0];

        u64 blackWeak =
            attackedByWhite[0]
            & ~doubleAttackedByBlack
            & attackedByBlack[QUEEN] | attackedByBlack[KING] | ~attackedByBlack[0];

        // King safety
        // whiteScore += KING_WEAK_SQUARE * countSetBits(whiteWeak & whiteKingRing);
        // blackScore += KING_WEAK_SQUARE * countSetBits(blackWeak & blackKingRing);
        whiteScore += KING_WEAK_SQUARE * countSetBits(whiteWeak & attackedByWhite[KING]);
        blackScore += KING_WEAK_SQUARE * countSetBits(blackWeak & attackedByBlack[KING]);

        whiteScore += blackKingAttackersWeight * kingAttackTable[blackKingAttackers] / 100;
        blackScore += whiteKingAttackersWeight * kingAttackTable[whiteKingAttackers] / 100;

        // Pawn shield, open files
        if (whiteKingSquare < 16) {
            whiteScore += KING_PAWN_SHIELD * Lookup::pawnsShield<true>(whiteKingSquare, g.board.WPawn);
            whiteScore += OPEN_FILES_AROUND_KING[Lookup::openFilesAround(whiteKingSquare, g.board.WPawn)];
        }
        if (blackKingSquare > 47) {
            blackScore += KING_PAWN_SHIELD * Lookup::pawnsShield<false>(blackKingSquare, g.board.BPawn);
            blackScore += OPEN_FILES_AROUND_KING[Lookup::openFilesAround(blackKingSquare, g.board.BPawn)];
        }

        // Tempo
        if (g.whiteToMove) whiteScore += S(10);
        else blackScore += S(10);
    }

    S s = (whiteScore + whitePieceScore) - (blackScore + blackPieceScore);
    int score = g.whiteToMove ? s.score(g.phase) : -s.score(g.phase);
    Transposition::evalTable.updateEntry(g.zobristHash, score);
    return score;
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
