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

u64 genPinMask(const u64 &bishops, const u64 &rooks, const u64 &queens, const u64 &enemyKing, const u64 &occ) {
    // Generate pin mask
    u64 sees;
    u64 mask = 0;

    int kingSquare = get_LSB(enemyKing);
    u64 kingDiag = *M42::BAttacks[kingSquare];
    u64 kingRook = *M42::RAttacks[kingSquare];

    u64 rookAttacks = (rooks | queens) & kingRook;
    u64 bishopAttacks = (bishops | queens) & kingDiag;

    while(rookAttacks) {
        int from = pop_LSB(rookAttacks);
        sees = M42::rook_attacks(from, enemyKing);
        sees &= M42::rook_attacks(kingSquare, SQUARE_BB[from]);
        if (countSetBits(sees & occ) == 1) {
            mask |= sees | SQUARE_BB[from];
        }
    }

    while(bishopAttacks) {
        int from = pop_LSB(bishopAttacks);
        sees = M42::bishop_attacks(from, enemyKing);
        sees &= M42::bishop_attacks(kingSquare, SQUARE_BB[from]);
        if (countSetBits(sees & occ) == 1) {
            mask |= sees | SQUARE_BB[from];
        }
    }

    return mask;
}

u64 genPinMaskWithoutAttackers(const u64 &bishops, const u64 &rooks, const u64 &queens, const u64 &enemyKing, const u64 &occ) {
    // Generate pin mask
    u64 sees;
    u64 mask = 0;

    int kingSquare = get_LSB(enemyKing);
    u64 kingDiag = *M42::BAttacks[kingSquare];
    u64 kingRook = *M42::RAttacks[kingSquare];

    u64 rookAttacks = (rooks | queens) & kingRook;
    u64 bishopAttacks = (bishops | queens) & kingDiag;

    while(rookAttacks) {
        int from = pop_LSB(rookAttacks);
        sees = M42::rook_attacks(from, enemyKing);
        sees &= M42::rook_attacks(kingSquare, SQUARE_BB[from]);
        if (countSetBits(sees & occ) == 1) {
            mask |= sees;
        }
    }

    while(bishopAttacks) {
        int from = pop_LSB(bishopAttacks);
        sees = M42::bishop_attacks(from, enemyKing);
        sees &= M42::bishop_attacks(kingSquare, SQUARE_BB[from]);
        if (countSetBits(sees & occ) == 1) {
            mask |= sees;
        }
    }

    return mask;
}

u64 getCheckMask(const bool &isWhite, const u64 &occ, const u64 &king, const u64 &enemyPawns, const u64 &enemyKnights, const u64 &enemyBishops, const u64 &enemyRooks, const u64 &enemyQueens, bool &isDoubleCheck) {
    isDoubleCheck = false;
    bool checkFound = false;
    int kingSquare = get_LSB(king);
    u64 sees;
    u64 attackers;
    u64 mask = 0;
    // rook check
    sees = M42::rook_attacks(kingSquare, occ);
    attackers = sees & (enemyRooks | enemyQueens);
    if (attackers) {
        if (countSetBits(attackers) > 1) {
            isDoubleCheck = true;
            return 0;
        }
        checkFound = true;
        mask = M42::rook_attacks(get_LSB(attackers), occ) & sees | attackers;
    }
    // bishop check
    sees = M42::bishop_attacks(kingSquare, occ);
    attackers = sees & (enemyBishops | enemyQueens);
    if (attackers) {
        if (countSetBits(attackers) > 1 || checkFound) {
            isDoubleCheck = true;
            return 0;
        }
        checkFound = true;
        mask = M42::bishop_attacks(get_LSB(attackers), occ) & sees | attackers;
    }
    // knight check
    sees = M42::knight_attacks(kingSquare);
    attackers = sees & enemyKnights;
    if (attackers) {
        if (checkFound) {
            isDoubleCheck = true;
            return 0;
        }
        checkFound = true;
        return attackers;
    }
    // pawn check
    if (isWhite) {
        sees = M42::pawn_attacks(0, kingSquare);
        attackers = sees & enemyPawns;
        if (attackers) {
            if (checkFound) {
                isDoubleCheck = true;
                return 0;
            }
            return attackers;
        }
    } else {
        sees = M42::pawn_attacks(1, kingSquare);
        attackers = sees & enemyPawns;
        if (attackers) {
            if (checkFound) {
                isDoubleCheck = true;
                return 0;
            }
            return attackers;;
        }
    }
    return mask;
}

bool isInCheck(
    const bool &isWhite, const u64 &pawns, const u64 &knights, const u64 &bishops, const u64 &rooks,
    const u64 &queens, const u64 &king, const u64 &occ, const u64 &enemyKing
) {
    int kingSquare = get_LSB(enemyKing);
    u64 sees;
    // rook check
    sees = M42::rook_attacks(kingSquare, occ);
    if (sees & (rooks | queens)) return true;
    // bishop check
    sees = M42::bishop_attacks(kingSquare, occ);
    if (sees & (bishops | queens)) return true;
    // knight check
    sees = M42::knight_attacks(kingSquare);
    if (sees & knights) return true;
    // pawn check
    if (isWhite) {
        sees = M42::pawn_attacks(1, kingSquare);
        if (sees & pawns) return true;
    } else {
        sees = M42::pawn_attacks(0, kingSquare);
        if (sees & pawns) return true;
    }
    return false;
}

bool isInSliderCheck(
    u64 bishops, u64 rooks, u64 queens,
    const u64 &occupied, const u64 &enemyKing
) {
    u64 bishopChecks = M42::bishop_attacks(get_LSB(enemyKing), occupied) & (bishops | queens);
    if (bishopChecks) {
        return true;
    }
    u64 rookChecks = M42::rook_attacks(get_LSB(enemyKing), occupied) & (rooks | queens);
    if (rookChecks) {
        return true;
    }
    return false;
}
