#pragma once
#include <vector>
#include "m42/m42.cpp"
#include "../board/game.cpp"
using namespace std;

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

bool isInCheck(const Game &game) {
    if (game.whiteToMove) {
        return isInCheck(
            false, game.board.BPawn, game.board.BKnight, game.board.BBishop, game.board.BRook,
            game.board.BQueen, game.board.BKing, game.board.Occupied, game.board.WKing
        );
    } else {
        return isInCheck(
            true, game.board.WPawn, game.board.WKnight, game.board.WBishop, game.board.WRook,
            game.board.WQueen, game.board.WKing, game.board.Occupied, game.board.BKing
        );
    }
}

namespace Movegen {
    vector<u32> getMoves(const Game &game) {
        vector<u32> allMoves;
        u64 pawns, knights, bishops, rooks, queens, king, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking, enemy, friendly;
        if (game.whiteToMove) {
            pawns = game.board.WPawn;
            knights = game.board.WKnight;
            bishops = game.board.WBishop;
            rooks = game.board.WRook;
            queens = game.board.WQueen;
            king = game.board.WKing;
            enemyPawns = game.board.BPawn;
            enemyknights = game.board.BKnight;
            enemybishops = game.board.BBishop;
            enemyrooks = game.board.BRook;
            enemyqueens = game.board.BQueen;
            enemyking = game.board.BKing;
            enemy = game.board.Black;
            friendly = game.board.White;
        } else {
            pawns = game.board.BPawn;
            knights = game.board.BKnight;
            bishops = game.board.BBishop;
            rooks = game.board.BRook;
            queens = game.board.BQueen;
            king = game.board.BKing;
            enemyPawns = game.board.WPawn;
            enemyknights = game.board.WKnight;
            enemybishops = game.board.WBishop;
            enemyrooks = game.board.WRook;
            enemyqueens = game.board.WQueen;
            enemyking = game.board.WKing;
            enemy = game.board.White;
            friendly = game.board.Black;
        }

        // if king is in bb, then check -> handle differently?
        u64 enemySees = sees(!game.whiteToMove, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking, game.board.Occupied ^ king);
        bool isStartingCheck = enemySees & king;

        // ---------- PAWNS ----------
        while(pawns) {
            int from = pop_LSB(pawns);
            u64 base_mask = SQUARE_BB[from]; // used to update occ bb (XOR)
            bool attacked = enemySees & base_mask;
            // 1. MOVES
            u64 moves = pawnMoves(game.whiteToMove, from, ~game.board.Occupied);
            while(moves) {
                int to = pop_LSB(moves);
                // check if valid move
                u64 occ_mask = set_bit_pure(base_mask, to);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking,
                        game.board.Occupied ^ occ_mask, king);
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
                }
                if (!isCheck) {
                    if (to >= 56 || to <= 7) {
                        allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, QUEEN, false));
                        allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, KNIGHT, false));
                        allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, BISHOP, false));
                        allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, ROOK, false));
                    } else {
                        allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, NO_PIECE, false));
                    }
                }
            }
            u64 captures = pawnCaptures(game.whiteToMove, from, enemy);
            while (captures) {
                int to = pop_LSB(captures);
                // check if valid move
                u64 enemy_mask = ~(SQUARE_BB[to]);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights & enemy_mask, enemybishops & enemy_mask,
                                enemyrooks & enemy_mask, enemyqueens & enemy_mask, enemyking, game.board.Occupied ^ base_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ base_mask, king);
                }
                if (!isCheck) {
                    int pieceCaptured = abs(game.getPieceAt(to));
                    if (to >= 56 || to <= 7) {
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, QUEEN, false));
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, KNIGHT, false));
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, BISHOP, false));
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, ROOK, false));
                    } else {
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, NO_PIECE, false));
                    }
                }
            }
            u64 enPassant = pawnEnPassant(game.whiteToMove, from, game.enPassantSquare);
            while (enPassant) {
                int to = pop_LSB(enPassant);
                int squareCaptured = game.enPassantSquare + (game.whiteToMove ? -8 : 8);
                // check if valid move
                u64 enemy_mask = game.whiteToMove ? ~(SQUARE_BB[squareCaptured]) : ~(100ULL << to);
                u64 occ_mask = set_bit_pure(base_mask, squareCaptured);
                bool isCheck = isStartingCheck ?
                    isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights, enemybishops,
                    enemyrooks, enemyqueens, enemyking, game.board.Occupied ^ occ_mask, king ) :
                        isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
                if (!isCheck) {
                    allMoves.push_back(Move::Move(from, to, PAWN, PAWN, NO_PIECE, true));
                }
            }
        }
        // ---------- KNIGHTS ----------
        while(knights) {
            int from = pop_LSB(knights);
            u64 base_mask = SQUARE_BB[from]; // used to update occ bb (XOR)
            u64 ka = M42::knight_attacks(from);
            u64 moves = ka & ~game.board.Occupied;
            bool attacked = enemySees & base_mask;
            while (moves) {
                int to = pop_LSB(moves);
                u64 occ_mask = set_bit_pure(base_mask, to);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking,
                        game.board.Occupied ^ occ_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
                }
                if (!isCheck) {
                    allMoves.push_back(Move::Move(from, to, KNIGHT, NO_PIECE, NO_PIECE, false));
                }
            }
            u64 captures = ka & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                u64 enemy_mask = ~(SQUARE_BB[to]);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights & enemy_mask, enemybishops & enemy_mask,
                        enemyrooks & enemy_mask, enemyqueens & enemy_mask, enemyking, game.board.Occupied ^ base_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ base_mask, king);
                }
                if (!isCheck) {
                    int pieceCaptured = abs(game.getPieceAt(to));
                    allMoves.push_back(Move::Move(from, to, KNIGHT, pieceCaptured, NO_PIECE, false));
                }
            }
        }
        // ---------- BISHOPS ----------
        while(bishops) {
            int from = pop_LSB(bishops);
            u64 base_mask = SQUARE_BB[from];
            u64 ba = M42::bishop_attacks(from, game.board.Occupied);
            u64 moves = ba & ~game.board.Occupied;
            bool attacked = enemySees & base_mask;
            while (moves) {
                int to = pop_LSB(moves);
                u64 occ_mask = set_bit_pure(base_mask, to);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking,
                        game.board.Occupied ^ occ_mask, king);
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
                }
                if (!isCheck) {
                    allMoves.push_back(Move::Move(from, to, BISHOP, NO_PIECE, NO_PIECE, false));
                }
            }
            u64 captures = ba & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                u64 enemy_mask = ~(SQUARE_BB[to]);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights & enemy_mask, enemybishops & enemy_mask,
                        enemyrooks & enemy_mask, enemyqueens & enemy_mask, enemyking, game.board.Occupied ^ base_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ base_mask, king);
                }
                if (!isCheck) {
                    int pieceCaptured = abs(game.getPieceAt(to));
                    allMoves.push_back(Move::Move(from, to, BISHOP, pieceCaptured, NO_PIECE, false));
                }
            }
        }
        // ---------- ROOKS ----------
        while(rooks) {
            int from = pop_LSB(rooks);
            u64 base_mask = SQUARE_BB[from];
            u64 ra = M42::rook_attacks(from, game.board.Occupied);
            u64 moves = ra & ~game.board.Occupied;
            bool attacked = enemySees & base_mask;
            while (moves) {
                int to = pop_LSB(moves);
                u64 occ_mask = set_bit_pure(base_mask, to);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking,
                        game.board.Occupied ^ occ_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
                }
                if (!isCheck) {
                    allMoves.push_back(Move::Move(from, to, ROOK, NO_PIECE, NO_PIECE, false));
                }
            }
            u64 captures = ra & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                u64 enemy_mask = ~(SQUARE_BB[to]);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights & enemy_mask, enemybishops & enemy_mask,
                    enemyrooks & enemy_mask, enemyqueens & enemy_mask, enemyking, game.board.Occupied ^ base_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ base_mask, king);
                }
                if (!isCheck) {
                    int pieceCaptured = abs(game.getPieceAt(to));
                    allMoves.push_back(Move::Move(from, to, ROOK, pieceCaptured, NO_PIECE, false));
                }
            }
        }
        // ---------- QUEENS ----------
        while(queens) {
            int from = pop_LSB(queens);
            u64 base_mask = SQUARE_BB[from];
            u64 qa = M42::queen_attacks(from, game.board.Occupied);
            u64 moves = qa & ~game.board.Occupied;
            bool attacked = enemySees & base_mask;
            while (moves) {
                int to = pop_LSB(moves);
                u64 occ_mask = set_bit_pure(base_mask, to);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking,
                        game.board.Occupied ^ occ_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
                }
                if (!isCheck) {
                    allMoves.push_back(Move::Move(from, to, QUEEN, NO_PIECE, NO_PIECE, false));
                }
            }
            u64 captures = qa & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                u64 enemy_mask = ~(SQUARE_BB[to]);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights & enemy_mask, enemybishops & enemy_mask,
                        enemyrooks & enemy_mask, enemyqueens & enemy_mask, enemyking, game.board.Occupied ^ base_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ base_mask, king);
                }
                if (!isCheck) {
                    int pieceCaptured = abs(game.getPieceAt(to));
                    allMoves.push_back(Move::Move(from, to, QUEEN, pieceCaptured, NO_PIECE, false));
                }
            }
        }
        // ---------- KING ----------
        while(king) {
            int from = pop_LSB(king);
            u64 ka = M42::king_attacks(from) & ~enemySees;
            u64 moves = ka & ~game.board.Occupied;
            while (moves) {
                int to = pop_LSB(moves);
                allMoves.push_back(Move::Move(from, to, KING, NO_PIECE, NO_PIECE, false));
            }
            u64 captures = ka & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                int pieceCaptured = abs(game.getPieceAt(to));
                allMoves.push_back(Move::Move(from, to, KING, pieceCaptured, NO_PIECE, false));
            }
        }
        // ---------- CASTLING ----------
        if (game.whiteToMove) {
            if (game.whiteCanCastleKingside) {
                if (!(game.board.Occupied & (FG1)) && !(enemySees & (EFG1))) {
                    allMoves.push_back(Move::Move(E1, G1, KING, NO_PIECE, NO_PIECE, false));
                }
            }
            if (game.whiteCanCastleQueenside) {
                if (!(game.board.Occupied & (BCD1)) && !(enemySees & (CDE1))) {
                    allMoves.push_back(Move::Move(E1, C1, KING, NO_PIECE, NO_PIECE, false));
                }
            }
        } else {
            if (game.blackCanCastleKingside) {
                if (!(game.board.Occupied & (FG8)) && !(enemySees & (EFG8))) {
                    allMoves.push_back(Move::Move(E8, G8, KING, NO_PIECE, NO_PIECE, false));
                }
            }
            if (game.blackCanCastleQueenside) {
                if (!(game.board.Occupied & (BCD8)) && !(enemySees & (CDE8))) {
                    allMoves.push_back(Move::Move(E8, C8, KING, NO_PIECE, NO_PIECE, false));
                }
            }
        }
        return allMoves;
    }

    vector<u32> getCaptures(const Game &game) {
        vector<u32> allMoves;
        u64 pawns, knights, bishops, rooks, queens, king, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking, enemy, friendly;
        if (game.whiteToMove) {
            pawns = game.board.WPawn;
            knights = game.board.WKnight;
            bishops = game.board.WBishop;
            rooks = game.board.WRook;
            queens = game.board.WQueen;
            king = game.board.WKing;
            enemyPawns = game.board.BPawn;
            enemyknights = game.board.BKnight;
            enemybishops = game.board.BBishop;
            enemyrooks = game.board.BRook;
            enemyqueens = game.board.BQueen;
            enemyking = game.board.BKing;
            enemy = game.board.Black;
            friendly = game.board.White;
        } else {
            pawns = game.board.BPawn;
            knights = game.board.BKnight;
            bishops = game.board.BBishop;
            rooks = game.board.BRook;
            queens = game.board.BQueen;
            king = game.board.BKing;
            enemyPawns = game.board.WPawn;
            enemyknights = game.board.WKnight;
            enemybishops = game.board.WBishop;
            enemyrooks = game.board.WRook;
            enemyqueens = game.board.WQueen;
            enemyking = game.board.WKing;
            enemy = game.board.White;
            friendly = game.board.Black;
        }

        u64 enemySees = sees(!game.whiteToMove, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking, game.board.Occupied ^ king);
        bool isStartingCheck = enemySees & king;

        // ---------- PAWNS ----------
        while(pawns) {
            int from = pop_LSB(pawns);
            u64 base_mask = SQUARE_BB[from]; // used to update occ bb (XOR)
            bool attacked = enemySees & base_mask;
            u64 captures = pawnCaptures(game.whiteToMove, from, enemy);
            while (captures) {
                int to = pop_LSB(captures);
                // check if valid move
                u64 enemy_mask = ~(SQUARE_BB[to]);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights & enemy_mask, enemybishops & enemy_mask,
                                enemyrooks & enemy_mask, enemyqueens & enemy_mask, enemyking, game.board.Occupied ^ base_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ base_mask, king);
                }
                if (!isCheck) {
                    int pieceCaptured = abs(game.getPieceAt(to));
                    if (to >= 56 || to <= 7) {
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, QUEEN, false));
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, KNIGHT, false));
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, BISHOP, false));
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, ROOK, false));
                    } else {
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, NO_PIECE, false));
                    }
                }
            }
            u64 enPassant = pawnEnPassant(game.whiteToMove, from, game.enPassantSquare);
            while (enPassant) {
                int to = pop_LSB(enPassant);
                int squareCaptured = game.enPassantSquare + (game.whiteToMove ? -8 : 8);
                // check if valid move
                u64 enemy_mask = game.whiteToMove ? ~(SQUARE_BB[squareCaptured]) : ~(100ULL << to);
                u64 occ_mask = set_bit_pure(base_mask, squareCaptured);
                bool isCheck = isStartingCheck ?
                    isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights, enemybishops,
                    enemyrooks, enemyqueens, enemyking, game.board.Occupied ^ occ_mask, king ) :
                        isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
                if (!isCheck) {
                    allMoves.push_back(Move::Move(from, to, PAWN, PAWN, NO_PIECE, true));
                }
            }
        }
        // ---------- KNIGHTS ----------
        while(knights) {
            int from = pop_LSB(knights);
            u64 base_mask = SQUARE_BB[from]; // used to update occ bb (XOR)
            bool attacked = enemySees & base_mask;
            u64 ka = M42::knight_attacks(from);
            u64 captures = ka & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                u64 enemy_mask = ~(SQUARE_BB[to]);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights & enemy_mask, enemybishops & enemy_mask,
                        enemyrooks & enemy_mask, enemyqueens & enemy_mask, enemyking, game.board.Occupied ^ base_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ base_mask, king);
                }
                if (!isCheck) {
                    int pieceCaptured = abs(game.getPieceAt(to));
                    allMoves.push_back(Move::Move(from, to, KNIGHT, pieceCaptured, NO_PIECE, false));
                }
            }
        }
        // ---------- BISHOPS ----------
        while(bishops) {
            int from = pop_LSB(bishops);
            u64 base_mask = SQUARE_BB[from];
            bool attacked = enemySees & base_mask;
            u64 ba = M42::bishop_attacks(from, game.board.Occupied);
            u64 captures = ba & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                u64 enemy_mask = ~(SQUARE_BB[to]);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights & enemy_mask, enemybishops & enemy_mask,
                        enemyrooks & enemy_mask, enemyqueens & enemy_mask, enemyking, game.board.Occupied ^ base_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ base_mask, king);
                }
                if (!isCheck) {
                    int pieceCaptured = abs(game.getPieceAt(to));
                    allMoves.push_back(Move::Move(from, to, BISHOP, pieceCaptured, NO_PIECE, false));
                }
            }
        }
        // ---------- ROOKS ----------
        while(rooks) {
            int from = pop_LSB(rooks);
            u64 base_mask = SQUARE_BB[from];
            bool attacked = enemySees & base_mask;
            u64 ra = M42::rook_attacks(from, game.board.Occupied);
            u64 captures = ra & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                u64 enemy_mask = ~(SQUARE_BB[to]);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights & enemy_mask, enemybishops & enemy_mask,
                    enemyrooks & enemy_mask, enemyqueens & enemy_mask, enemyking, game.board.Occupied ^ base_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ base_mask, king);
                }
                if (!isCheck) {
                    int pieceCaptured = abs(game.getPieceAt(to));
                    allMoves.push_back(Move::Move(from, to, ROOK, pieceCaptured, NO_PIECE, false));
                }
            }
        }
        // ---------- QUEENS ----------
        while(queens) {
            int from = pop_LSB(queens);
            u64 base_mask = SQUARE_BB[from];
            bool attacked = enemySees & base_mask;
            u64 qa = M42::queen_attacks(from, game.board.Occupied);
            u64 captures = qa & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                u64 enemy_mask = ~(SQUARE_BB[to]);
                bool isCheck = false;
                if (isStartingCheck) {
                    isCheck = isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights & enemy_mask, enemybishops & enemy_mask,
                        enemyrooks & enemy_mask, enemyqueens & enemy_mask, enemyking, game.board.Occupied ^ base_mask, king );
                } else if (attacked) {
                    isCheck = isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ base_mask, king);
                }
                if (!isCheck) {
                    int pieceCaptured = abs(game.getPieceAt(to));
                    allMoves.push_back(Move::Move(from, to, QUEEN, pieceCaptured, NO_PIECE, false));
                }
            }
        }
        // ---------- KING ----------
        while(king) {
            int from = pop_LSB(king);
            u64 ka = M42::king_attacks(from) & ~enemySees;
            u64 captures = ka & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                int pieceCaptured = abs(game.getPieceAt(to));
                allMoves.push_back(Move::Move(from, to, KING, pieceCaptured, NO_PIECE, false));
            }
        }
        return allMoves;
    }
}

int perft(Game &game, int depth) {
    if (depth == 0) return 1;
    int count = 0;

    auto moves = Movegen::getMoves(game);
    for (u32 move : moves) {
        UnmakeInfo ui = game.makeMove(move);
        count += perft(game, depth - 1);
        game.unmakeMove(move, ui);
        // cout << toAlgebraic(move.from) << toAlgebraic(move.to) << endl;
    }
    return count;
}
