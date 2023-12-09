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

bool isValidMove(
    const u16 &from, const u16 &to, const Game &game,
    const bool &pinned, const u64 &pinMask, const u64 &king,
    const u64 &enemybishops, const u64 &enemyrooks, const u64 &enemyqueens
) {
    u64 occ_mask = SQUARE_BB[from] | SQUARE_BB[to];
    if (pinned) {
        if (SQUARE_BB[to] & pinMask) {
            return not isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
        } else return false;
    }
    return true;
}

bool isValidCapture(
    const u16 &from, const u16 &to, const Game &game,
    const bool &pinned, const u64 &pinMask, const u64 &king,
    const u64 &enemybishops, const u64 &enemyrooks, const u64 &enemyqueens
) {
    u64 occ_mask = SQUARE_BB[from];
    u64 enemy_mask = ~(SQUARE_BB[to]);
    if (pinned) {
        if (SQUARE_BB[to] & pinMask) {
            return not isInSliderCheck(enemybishops & enemy_mask, enemyrooks & enemy_mask, enemyqueens & enemy_mask, game.board.Occupied ^ occ_mask, king);
        } else return false;
    }
    return true;
}

bool deliversCheck(const Game &game, const u16 &from, const u16 &to, const u64 &enemyPinMask, const u64 &enemyking, const u64 &fBishops, const u64 &fRooks, const u64 &fQueens, const int &piece) {
    u64 occ = game.board.Occupied ^ SQUARE_BB[from] | SQUARE_BB[to];
    if (SQUARE_BB[from] & enemyPinMask) {
        if (!(SQUARE_BB[to] & enemyPinMask)) {
            return true;
        } else {
            if (isInSliderCheck(fBishops, fRooks, fQueens, occ, enemyking)) {
                return true;
            }
        }
    }
    switch (piece) {
        case PAWN:
            return pawnSees(game.whiteToMove, SQUARE_BB[to]) & enemyking;
        case KNIGHT:
            return M42::knight_attacks(to) & enemyking;
        case BISHOP:
            return M42::bishop_attacks(to, occ) & enemyking;
        case ROOK:
            return M42::rook_attacks(to, occ) & enemyking;
        case QUEEN:
            return M42::queen_attacks(to, occ) & enemyking;
        default:
            return false;
    }
}

namespace Movegen {
    void addPawnMoves(
        vector<u32> &allMoves, const Game &game, const u16 &from, u64 &moves,
        const bool &pinned, const u64 &pinMask, const u64 &enemyPinMask, const u64 &king,
        const u64 &enemybishops, const u64 &enemyrooks, const u64 &enemyqueens, const u64 &enemyking,
        const u64 & fBishops, const u64 & fRooks, const u64 & fQueens
    ) {
        while(moves) {
            int to = pop_LSB(moves);
            bool valid = isValidMove(
                from, to, game, pinned, pinMask,
                king, enemybishops, enemyrooks, enemyqueens);
            if (valid) {
                if (to >= 56 || to <= 7) {
                    bool qc = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, QUEEN);
                    allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, QUEEN, false, qc, game.isCheck));
                    bool nc = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, KNIGHT);
                    allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, KNIGHT, false, nc, game.isCheck));
                    bool bc = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, BISHOP);
                    allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, BISHOP, false, bc, game.isCheck));
                    bool rc = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, ROOK);
                    allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, ROOK, false, rc, game.isCheck));
                } else {
                    bool check = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, PAWN);
                    allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, NO_PIECE, false, check, game.isCheck));
                }
            }
        }
    }

    void addPawnCaptures(
        vector<u32> &allMoves, const Game &game, const u16 &from, u64 &moves,
        const bool &pinned, const u64 &pinMask, const u64 &enemyPinMask, const u64 &king,
        const u64 &enemybishops, const u64 &enemyrooks, const u64 &enemyqueens, const u64 &enemyking,
        const u64 & fBishops, const u64 & fRooks, const u64 & fQueens
    ) {
        while (moves) {
            int to = pop_LSB(moves);
            // check if valid move
            u64 base_mask = SQUARE_BB[from];
            u64 enemy_mask = ~(SQUARE_BB[to]);
            bool valid = isValidCapture(
                from, to, game, pinned, pinMask,
                king, enemybishops, enemyrooks, enemyqueens);
            if (valid) {
                int pieceCaptured = abs(game.getPieceAt(to));
                bool sc = false;
                if (base_mask & enemyPinMask) {
                    if (!(SQUARE_BB[to] & enemyPinMask)) {
                        sc = true;
                    } else {
                        sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ base_mask, enemyking);
                    }
                }
                if (to >= 56 || to <= 7) {
                    bool qc = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, QUEEN);
                    allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, QUEEN, false, qc, game.isCheck));
                    bool nc = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, KNIGHT);
                    allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, KNIGHT, false, nc, game.isCheck));
                    bool bc = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, BISHOP);
                    allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, BISHOP, false, bc, game.isCheck));
                    bool rc = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, ROOK);
                    allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, ROOK, false, rc, game.isCheck));
                } else {
                    bool check = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, PAWN);
                    allMoves.push_back(Move::Move(from, to, PAWN, NO_PIECE, NO_PIECE, false, check, game.isCheck));
                }
            }
        }
    }

    void addMoves(
        vector<u32> &allMoves, const Game &game, const u16 &from, u64 &moves,
        const u64 &pinMask, const u64 &enemyPinMask, const u64 &king,
        const u64 &enemybishops, const u64 &enemyrooks, const u64 &enemyqueens, const u64 &enemyking,
        const u64 & fBishops, const u64 & fRooks, const u64 & fQueens, const int &piece
    ) {
        while (moves) {
            int to = pop_LSB(moves);
            bool pinned = SQUARE_BB[from] & pinMask;
            bool valid = isValidMove(
                from, to, game, pinned, pinMask,
                king, enemybishops, enemyrooks, enemyqueens);
            if (valid) {
                bool c = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, piece);
                allMoves.push_back(Move::Move(from, to, KNIGHT, NO_PIECE, NO_PIECE, false, c, game.isCheck));
            }
        }
    }

    void addCaptures(
        vector<u32> &allMoves, const Game &game, const u16 &from, u64 &moves,
        const u64 &pinMask, const u64 &enemyPinMask, const u64 &king,
        const u64 &enemybishops, const u64 &enemyrooks, const u64 &enemyqueens, const u64 &enemyking,
        const u64 & fBishops, const u64 & fRooks, const u64 & fQueens, const int &piece
    ) {
        while (moves) {
            int to = pop_LSB(moves);
            bool pinned = SQUARE_BB[from] & pinMask;
            u64 enemy_mask = ~(SQUARE_BB[to]);
            bool isCheck = false;
            bool valid = isValidCapture(
                from, to, game, pinned, pinMask,
                king, enemybishops, enemyrooks, enemyqueens);
            if (valid) {
                bool c = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, piece);
                int pieceCaptured = abs(game.getPieceAt(to));
                allMoves.push_back(Move::Move(from, to, KNIGHT, pieceCaptured, NO_PIECE, false, c, game.isCheck));
            }
        }
    }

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

        u64 pinMask = genPinMask(enemybishops, enemyrooks, enemyqueens, king, game.board.Occupied);
        u64 enemyPinMask = genPinMask(bishops, rooks, queens, enemyking, game.board.Occupied);
        u64 enemySees = sees(!game.whiteToMove, enemyPawns, enemyknights, enemybishops, enemyrooks, enemyqueens, enemyking, game.board.Occupied ^ king);
        
        if (game.isCheck) {
            // TODO: evasions movegen
        }

        // ---------- PAWNS ----------
        while(pawns) {
            int from = pop_LSB(pawns);
            u64 base_mask = SQUARE_BB[from];
            bool pinned = base_mask & pinMask;
            // 1. MOVES & CAPTURES
            u64 moves = pawnMoves(game.whiteToMove, from, ~game.board.Occupied);
            addPawnMoves(allMoves, game, from, moves, pinned, pinMask, enemyPinMask, king, enemybishops, enemyrooks, enemyqueens, enemyking, fBishops, fRooks, fQueens);
            u64 captures = pawnCaptures(game.whiteToMove, from, enemy);
            addPawnCaptures(allMoves, game, from, captures, pinned, pinMask, enemyPinMask, king, enemybishops, enemyrooks, enemyqueens, enemyking, fBishops, fRooks, fQueens);
            // 2. EN PASSANT
            u64 enPassant = pawnEnPassant(game.whiteToMove, from, game.enPassantSquare);
            while (enPassant) {
                int to = pop_LSB(enPassant);
                int squareCaptured = game.enPassantSquare + (game.whiteToMove ? -8 : 8);
                // check if valid move
                u64 enemy_mask = game.whiteToMove ? ~(SQUARE_BB[squareCaptured]) : ~(100ULL << to);
                u64 occ_mask = set_bit_pure(base_mask, squareCaptured);
                set_bit(occ_mask, to);
                bool isCheck = isInSliderCheck(enemybishops, enemyrooks, enemyqueens, game.board.Occupied ^ occ_mask, king);
                if (!isCheck) {
                    bool sc = isInSliderCheck(fBishops, fRooks, fQueens, game.board.Occupied ^ occ_mask, enemyking);
                    bool c = pawnSees(game.whiteToMove, SQUARE_BB[to]) & enemyking;
                    allMoves.push_back(Move::Move(from, to, PAWN, PAWN, NO_PIECE, true, sc || c, game.isCheck));
                }
            }
        }
        // ---------- KNIGHTS ----------
        while(knights) {
            int from = pop_LSB(knights);
            u64 ka = M42::knight_attacks(from);
            u64 moves = ka & ~game.board.Occupied;
            addMoves(allMoves, game, from, moves, pinMask, enemyPinMask, king, enemybishops, enemyrooks, enemyqueens, enemyking, fBishops, fRooks, fQueens, KNIGHT);
            u64 captures = ka & enemy;
            addCaptures(allMoves, game, from, captures, pinMask, enemyPinMask, king, enemybishops, enemyrooks, enemyqueens, enemyking, fBishops, fRooks, fQueens, KNIGHT);
        }
        // ---------- BISHOPS ----------
        while(bishops) {
            int from = pop_LSB(bishops);
            u64 ba = M42::bishop_attacks(from, game.board.Occupied);
            u64 moves = ba & ~game.board.Occupied;
            addMoves(allMoves, game, from, moves, pinMask, enemyPinMask, king, enemybishops, enemyrooks, enemyqueens, enemyking, fBishops, fRooks, fQueens, BISHOP);
            u64 captures = ba & enemy;
            addCaptures(allMoves, game, from, captures, pinMask, enemyPinMask, king, enemybishops, enemyrooks, enemyqueens, enemyking, fBishops, fRooks, fQueens, BISHOP);
        }
        // ---------- ROOKS ----------
        while(rooks) {
            int from = pop_LSB(rooks);
            u64 ra = M42::rook_attacks(from, game.board.Occupied);
            u64 moves = ra & ~game.board.Occupied;
            addMoves(allMoves, game, from, moves, pinMask, enemyPinMask, king, enemybishops, enemyrooks, enemyqueens, enemyking, fBishops, fRooks, fQueens, ROOK);
            u64 captures = ra & enemy;
            addCaptures(allMoves, game, from, captures, pinMask, enemyPinMask, king, enemybishops, enemyrooks, enemyqueens, enemyking, fBishops, fRooks, fQueens, ROOK);
        }
        // ---------- QUEENS ----------
        while(queens) {
            int from = pop_LSB(queens);
            u64 qa = M42::queen_attacks(from, game.board.Occupied);
            u64 moves = qa & ~game.board.Occupied;
            addMoves(allMoves, game, from, moves, pinMask, enemyPinMask, king, enemybishops, enemyrooks, enemyqueens, enemyking, fBishops, fRooks, fQueens, QUEEN);
            u64 captures = qa & enemy;
            addCaptures(allMoves, game, from, captures, pinMask, enemyPinMask, king, enemybishops, enemyrooks, enemyqueens, enemyking, fBishops, fRooks, fQueens, QUEEN);
        }
        // ---------- KING ----------
        while(king) {
            int from = pop_LSB(king);
            u64 ka = M42::king_attacks(from) & ~enemySees;
            u64 moves = ka & ~game.board.Occupied;
            while (moves) {
                int to = pop_LSB(moves);
                bool c = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, KING);
                allMoves.push_back(Move::Move(from, to, KING, NO_PIECE, NO_PIECE, false, c, game.isCheck));
            }
            u64 captures = ka & enemy;
            while (captures) {
                int to = pop_LSB(captures);
                int pieceCaptured = abs(game.getPieceAt(to));
                bool c = deliversCheck(game, from, to, enemyPinMask, enemyking, fBishops, fRooks, fQueens, KING);
                allMoves.push_back(Move::Move(from, to, KING, pieceCaptured, NO_PIECE, false, c, game.isCheck));
            }
        }
        // ---------- CASTLING ----------
        if (game.whiteToMove) {
            if (game.whiteCanCastleKingside) {
                if (!(game.board.Occupied & (FG1)) && !(enemySees & (EFG1))) {
                    bool sc = isInSliderCheck(0, SQUARE_BB[F1], 0, game.board.Occupied ^ SQUARE_BB[E1], enemyking);
                    allMoves.push_back(Move::Move(E1, G1, KING, NO_PIECE, NO_PIECE, false, sc, false));
                }
            }
            if (game.whiteCanCastleQueenside) {
                if (!(game.board.Occupied & (BCD1)) && !(enemySees & (CDE1))) {
                    bool sc = isInSliderCheck(0, SQUARE_BB[D1], 0, game.board.Occupied ^ SQUARE_BB[E1], enemyking);
                    allMoves.push_back(Move::Move(E1, C1, KING, NO_PIECE, NO_PIECE, false, sc, false));
                }
            }
        } else {
            if (game.blackCanCastleKingside) {
                if (!(game.board.Occupied & (FG8)) && !(enemySees & (EFG8))) {
                    bool sc = isInSliderCheck(0, SQUARE_BB[F8], 0, game.board.Occupied ^ SQUARE_BB[E8], enemyking);
                    allMoves.push_back(Move::Move(E8, G8, KING, NO_PIECE, NO_PIECE, false, sc, false));
                }
            }
            if (game.blackCanCastleQueenside) {
                if (!(game.board.Occupied & (BCD8)) && !(enemySees & (CDE8))) {
                    bool sc = isInSliderCheck(0, SQUARE_BB[D8], 0, game.board.Occupied ^ SQUARE_BB[E8], enemyking);
                    allMoves.push_back(Move::Move(E8, C8, KING, NO_PIECE, NO_PIECE, false, sc, false));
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
