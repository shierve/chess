#pragma once
#include <vector>
#include "m42/m42.cpp"
#include "../board/game.cpp"
#include "utils.cpp"
using namespace std;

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
        u64 fBishops = bishops;
        u64 fRooks = rooks;
        u64 fQueens = queens;

        u64 enemySees = sees(!game.whiteToMove, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking, game.board.Occupied ^ king);
        bool isStartingCheck = game.isCheck;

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
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ occ_mask, enemyking);
                    if (to >= 56 || to <= 7) {
                        bool isQCheck = M42::queen_attacks(to, game.board.Occupied ^ occ_mask) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, QUEEN, false, sc || isQCheck, isStartingCheck));
                        bool isNCheck = M42::knight_attacks(to) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, KNIGHT, false, sc || isNCheck, isStartingCheck));
                        bool isBCheck = M42::bishop_attacks(to, game.board.Occupied ^ occ_mask) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, BISHOP, false, sc || isBCheck, isStartingCheck));
                        bool isRCheck = M42::rook_attacks(to, game.board.Occupied ^ occ_mask) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, ROOK, false, sc || isRCheck, isStartingCheck));
                    } else {
                        bool c = pawnSees(game.whiteToMove, SQUARE_BB[to]) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, NO_PIECE, false, sc || c, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ base_mask, enemyking);
                    if (to >= 56 || to <= 7) {
                        bool isQCheck = M42::queen_attacks(to, game.board.Occupied ^ base_mask) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, QUEEN, false, sc || isQCheck, isStartingCheck));
                        bool isNCheck = M42::knight_attacks(to) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, KNIGHT, false, sc || isNCheck, isStartingCheck));
                        bool isBCheck = M42::bishop_attacks(to, game.board.Occupied ^ base_mask) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, BISHOP, false, sc || isBCheck, isStartingCheck));
                        bool isRCheck = M42::rook_attacks(to, game.board.Occupied ^ base_mask) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, ROOK, false, sc || isRCheck, isStartingCheck));
                    } else {
                        bool c = pawnSees(game.whiteToMove, SQUARE_BB[to]) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, NO_PIECE, false, sc || c, isStartingCheck));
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
                set_bit(occ_mask, to);
                bool isCheck = isStartingCheck ?
                    isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights, enemybishops,
                    enemyrooks, enemyqueens, enemyking, game.board.Occupied ^ occ_mask, king ) :
                        isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
                if (!isCheck) {
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ occ_mask, enemyking);
                    bool c = pawnSees(game.whiteToMove, SQUARE_BB[to]) & enemyking;
                    allMoves.push_back(Move::Move(from, to, PAWN, PAWN, NO_PIECE, true, sc || c, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ occ_mask, enemyking);
                    bool c = M42::knight_attacks(to) & enemyking;
                    allMoves.push_back(Move::Move(from, to, KNIGHT, NO_PIECE, NO_PIECE, false, sc || c, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ base_mask, enemyking);
                    bool c = M42::knight_attacks(to) & enemyking;
                    allMoves.push_back(Move::Move(from, to, KNIGHT, pieceCaptured, NO_PIECE, false, sc || c, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops ^ occ_mask, fRooks, fQueens, game.board.Occupied ^ occ_mask, enemyking);
                    allMoves.push_back(Move::Move(from, to, BISHOP, NO_PIECE, NO_PIECE, false, sc, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops ^ base_mask ^ SQUARE_BB[to], fRooks, fQueens, game.board.Occupied ^ base_mask, enemyking);
                    allMoves.push_back(Move::Move(from, to, BISHOP, pieceCaptured, NO_PIECE, false, sc, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops, fRooks ^ occ_mask, fQueens, game.board.Occupied ^ occ_mask, enemyking);
                    allMoves.push_back(Move::Move(from, to, ROOK, NO_PIECE, NO_PIECE, false, sc, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops, fRooks ^ base_mask ^ SQUARE_BB[to], fQueens, game.board.Occupied ^ base_mask, enemyking);
                    allMoves.push_back(Move::Move(from, to, ROOK, pieceCaptured, NO_PIECE, false, sc, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens ^ occ_mask, game.board.Occupied ^ occ_mask, enemyking);
                    allMoves.push_back(Move::Move(from, to, QUEEN, NO_PIECE, NO_PIECE, false, sc, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens ^ base_mask ^ SQUARE_BB[to], game.board.Occupied ^ base_mask, enemyking);
                    allMoves.push_back(Move::Move(from, to, QUEEN, pieceCaptured, NO_PIECE, false, sc, isStartingCheck));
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
                bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ SQUARE_BB[from] ^ SQUARE_BB[to], enemyking);
                allMoves.push_back(Move::Move(from, to, KING, NO_PIECE, NO_PIECE, false, sc, isStartingCheck));
            }
            u64 captures = ka & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                int pieceCaptured = abs(game.getPieceAt(to));
                bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ SQUARE_BB[from], enemyking);
                allMoves.push_back(Move::Move(from, to, KING, pieceCaptured, NO_PIECE, false, sc, isStartingCheck));
            }
        }
        // ---------- CASTLING ----------
        if (game.whiteToMove) {
            if (game.whiteCanCastleKingside) {
                if (!(game.board.Occupied & (FG1)) && !(enemySees & (EFG1))) {
                    bool sc = isInSliderCheck(0, SQUARE_BB[F1], 0, game.board.Occupied ^ SQUARE_BB[E1], enemyking);
                    allMoves.push_back(Move::Move(E1, G1, KING, NO_PIECE, NO_PIECE, false, sc, isStartingCheck));
                }
            }
            if (game.whiteCanCastleQueenside) {
                if (!(game.board.Occupied & (BCD1)) && !(enemySees & (CDE1))) {
                    bool sc = isInSliderCheck(0, SQUARE_BB[D1], 0, game.board.Occupied ^ SQUARE_BB[E1], enemyking);
                    allMoves.push_back(Move::Move(E1, C1, KING, NO_PIECE, NO_PIECE, false, sc, isStartingCheck));
                }
            }
        } else {
            if (game.blackCanCastleKingside) {
                if (!(game.board.Occupied & (FG8)) && !(enemySees & (EFG8))) {
                    bool sc = isInSliderCheck(0, SQUARE_BB[F8], 0, game.board.Occupied ^ SQUARE_BB[E8], enemyking);
                    allMoves.push_back(Move::Move(E8, G8, KING, NO_PIECE, NO_PIECE, false, sc, isStartingCheck));
                }
            }
            if (game.blackCanCastleQueenside) {
                if (!(game.board.Occupied & (BCD8)) && !(enemySees & (CDE8))) {
                    bool sc = isInSliderCheck(0, SQUARE_BB[D8], 0, game.board.Occupied ^ SQUARE_BB[E8], enemyking);
                    allMoves.push_back(Move::Move(E8, C8, KING, NO_PIECE, NO_PIECE, false, sc, isStartingCheck));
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
        u64 fBishops = bishops;
        u64 fRooks = rooks;
        u64 fQueens = queens;

        u64 enemySees = sees(!game.whiteToMove, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking, game.board.Occupied ^ king);
        bool isStartingCheck = game.isCheck;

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
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ base_mask, enemyking);
                    if (to >= 56 || to <= 7) {
                        bool isQCheck = M42::queen_attacks(to, game.board.Occupied ^ base_mask) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, QUEEN, false, sc || isQCheck, isStartingCheck));
                        bool isNCheck = M42::knight_attacks(to) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, KNIGHT, false, sc || isNCheck, isStartingCheck));
                        bool isBCheck = M42::bishop_attacks(to, game.board.Occupied ^ base_mask) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, BISHOP, false, sc || isBCheck, isStartingCheck));
                        bool isRCheck = M42::rook_attacks(to, game.board.Occupied ^ base_mask) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, ROOK, false, sc || isRCheck, isStartingCheck));
                    } else {
                        bool c = pawnSees(game.whiteToMove, SQUARE_BB[to]) & enemyking;
                        allMoves.push_back(Move::Move(from, to, PAWN, pieceCaptured, NO_PIECE, false, sc || c, isStartingCheck));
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
                set_bit(occ_mask, to);
                bool isCheck = isStartingCheck ?
                    isInCheck(!game.whiteToMove, enemyPawns & enemy_mask, enemyknights, enemybishops,
                    enemyrooks, enemyqueens, enemyking, game.board.Occupied ^ occ_mask, king ) :
                        isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
                if (!isCheck) {
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ occ_mask, enemyking);
                    bool c = pawnSees(game.whiteToMove, SQUARE_BB[to]) & enemyking;
                    allMoves.push_back(Move::Move(from, to, PAWN, PAWN, NO_PIECE, true, sc || c, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ base_mask, enemyking);
                    bool c = M42::knight_attacks(to) & enemyking;
                    allMoves.push_back(Move::Move(from, to, KNIGHT, pieceCaptured, NO_PIECE, false, sc || c, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops ^ base_mask ^ SQUARE_BB[to], fRooks, fQueens, game.board.Occupied ^ base_mask, enemyking);
                    allMoves.push_back(Move::Move(from, to, BISHOP, pieceCaptured, NO_PIECE, false, sc, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops, fRooks ^ base_mask ^ SQUARE_BB[to], fQueens, game.board.Occupied ^ base_mask, enemyking);
                    allMoves.push_back(Move::Move(from, to, ROOK, pieceCaptured, NO_PIECE, false, sc, isStartingCheck));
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
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens ^ base_mask ^ SQUARE_BB[to], game.board.Occupied ^ base_mask, enemyking);
                    allMoves.push_back(Move::Move(from, to, QUEEN, pieceCaptured, NO_PIECE, false, sc, isStartingCheck));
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
                bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ SQUARE_BB[from], enemyking);
                allMoves.push_back(Move::Move(from, to, KING, pieceCaptured, NO_PIECE, false, sc, isStartingCheck));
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
    }
    return count;
}
