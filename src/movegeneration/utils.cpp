#pragma once
#include "../utils/utils.cpp"
#include "m42/m42.cpp"

u64 pawnMoves(const bool &isWhite, const u16 &from, const u64 &emptySquares) {
    u64 pawnBitboard = SQUARE_BB[from];
    if (isWhite) {
        u64 singlePush = (pawnBitboard << 8) & emptySquares;
        u64 doublePush = ((singlePush & RANK_3) << 8) & emptySquares;
        u64 allMoves = singlePush | doublePush;
        return allMoves;
    }
    u64 singlePush = (pawnBitboard >> 8) & emptySquares;
    u64 doublePush = ((singlePush & RANK_6) >> 8) & emptySquares;
    u64 allMoves = singlePush | doublePush;
    return allMoves;
}

u64 pawnCaptures(const bool &isWhite, const u16 &from, const u64 &enemy) {
    if (isWhite) {
        return M42::PawnAttacks[0][from] & enemy;
    }
    return M42::PawnAttacks[1][from] & enemy;
}

u64 pawnEnPassant(const bool &isWhite, const u16 &from, const u16 &enPassantSquare) {
    if (enPassantSquare == NO_SQUARE) return 0;
    if (M42::PawnAttacks[isWhite ? 0 : 1][from] & SQUARE_BB[enPassantSquare]) {
        return SQUARE_BB[enPassantSquare];
    }
    return 0;
}

u64 pawnSees(const bool &isWhite, const u64 &pawnBitboard) {
    if (isWhite) {
        u64 leftCapture = (pawnBitboard << 7) & ~FILE_H;
        u64 rightCapture = (pawnBitboard << 9) & ~FILE_A;
        u64 allCaptures = leftCapture | rightCapture;
        return allCaptures;
    }
    u64 leftCapture = (pawnBitboard >> 7) & ~FILE_A;
    u64 rightCapture = (pawnBitboard >> 9) & ~FILE_H;
    u64 allCaptures = leftCapture | rightCapture;
    return allCaptures;
}

u64 knightSees(const u64 &knights) {
    return  (((knights >> 6)  | (knights << 10)) & ~FILE_AB) |
            (((knights >> 10) | (knights << 6))  & ~FILE_GH) |
            (((knights >> 15) | (knights << 17)) & ~FILE_A)  |
            (((knights >> 17) | (knights << 15)) & ~FILE_H);
}

u64 sees(const bool &isWhite, const u64 &pawns, const u64 &knights, u64 bishops, u64 rooks, u64 queens, const u64 &king, const u64 &occupied) {
    u64 enemy = pawnSees(isWhite, pawns);
    enemy |= knightSees(knights);

    while(bishops) {
        int from = pop_LSB(bishops);
        enemy |= M42::bishop_attacks(from, occupied);
    }
    while(rooks) {
        int from = pop_LSB(rooks);
        enemy |= M42::rook_attacks(from, occupied);
    }
    while(queens) {
        int from = pop_LSB(queens);
        enemy |= M42::queen_attacks(from, occupied);
    }

    enemy |= M42::king_attacks(get_LSB(king));
    return enemy;
}

u64 seesNoPawn(const u64 &knights, u64 bishops, u64 rooks, u64 queens, const u64 &king, const u64 &occupied) {
    u64 enemy = knightSees(knights);

    while(bishops) {
        int from = pop_LSB(bishops);
        enemy |= M42::bishop_attacks(from, occupied);
    }
    while(rooks) {
        int from = pop_LSB(rooks);
        enemy |= M42::rook_attacks(from, occupied);
    }
    while(queens) {
        int from = pop_LSB(queens);
        enemy |= M42::queen_attacks(from, occupied);
    }

    enemy |= M42::king_attacks(get_LSB(king));
    return enemy;
}

bool isInCheck(
    const bool &isWhite, const u64 &pawns, const u64 &knights, const u64 &bishops, const u64 &rooks,
    const u64 &queens, const u64 &king, const u64 &occupied, const u64 &enemyKing
) {
    u64 attacks = sees(isWhite, pawns, knights, bishops, rooks, queens, king, occupied);
    return enemyKing & attacks;
}

bool isInSliderCheck(
    u64 bishops, u64 rooks, u64 queens,
    const u64 &occupied, const u64 &enemyKing
) {
    u64 enemy = 0;
    while(bishops) {
        int from = pop_LSB(bishops);
        enemy |= M42::bishop_attacks(from, occupied);
    }
    while(rooks) {
        int from = pop_LSB(rooks);
        enemy |= M42::rook_attacks(from, occupied);
    }
    while(queens) {
        int from = pop_LSB(queens);
        enemy |= M42::queen_attacks(from, occupied);
    }
    return enemyKing & enemy;
}