#pragma once
#include "../board/game.cpp"
#include "lookup.cpp"

struct PS {
    int piece;
    int square;

    PS(const int &piece, const int &square) : piece(piece), square(square) {}
};

// Static exchange evaluation
namespace SEE {
    PS getSmallestAttacker(const bool &isWhite, const Game &game, const int &square) {
        u64 pawnAttackers = pawnSees(!isWhite, SQUARE_BB[square]) & (isWhite ? game.board.WPawn : game.board.BPawn);
        if (pawnAttackers) {
            return PS((isWhite? PAWN : BPAWN), get_LSB(pawnAttackers));
        }
        u64 knightAttackers = knightSees(SQUARE_BB[square]) & (isWhite ? game.board.WKnight : game.board.BKnight);
        if (knightAttackers) {
            return PS((isWhite? KNIGHT : BKNIGHT), get_LSB(knightAttackers));
        }
        u64 bishopAttackers = M42::bishop_attacks(square, game.board.Occupied) & (isWhite ? game.board.WBishop : game.board.BBishop);
        if (bishopAttackers) {
            return PS((isWhite? BISHOP : BBISHOP), get_LSB(bishopAttackers));
        }
        u64 rookAttackers = M42::rook_attacks(square, game.board.Occupied) & (isWhite ? game.board.WRook : game.board.BRook);
        if (rookAttackers) {
            return PS((isWhite? ROOK : BROOK), get_LSB(rookAttackers));
        }
        u64 queenAttackers = M42::queen_attacks(square, game.board.Occupied) & (isWhite ? game.board.WQueen : game.board.BQueen);
        if (queenAttackers) {
            return PS((isWhite? QUEEN : BQUEEN), get_LSB(queenAttackers));
        }
        u64 kingAttackers = M42::king_attacks(square) & (isWhite ? game.board.WKing : game.board.BKing);
        if (kingAttackers) {
            return PS((isWhite? KING : BKING), get_LSB(kingAttackers));
        }
        return PS(NO_PIECE, NO_SQUARE);
    }

    PS getSmallestMover(const bool &isWhite, const Game &game, const int &square) {
        // Not including pawns (used for passed pawn stopping eval)
        u64 knightAttackers = knightSees(SQUARE_BB[square]) & (isWhite ? game.board.WKnight : game.board.BKnight);
        if (knightAttackers) {
            return PS((isWhite? KNIGHT : BKNIGHT), pop_LSB(knightAttackers));
        }
        u64 bishopAttackers = M42::bishop_attacks(square, game.board.Occupied) & (isWhite ? game.board.WBishop : game.board.BBishop);
        if (bishopAttackers) {
            return PS((isWhite? BISHOP : BBISHOP), pop_LSB(bishopAttackers));
        }
        u64 rookAttackers = M42::rook_attacks(square, game.board.Occupied) & (isWhite ? game.board.WRook : game.board.BRook);
        if (rookAttackers) {
            return PS((isWhite? ROOK : BROOK), pop_LSB(rookAttackers));
        }
        u64 queenAttackers = M42::queen_attacks(square, game.board.Occupied) & (isWhite ? game.board.WQueen : game.board.BQueen);
        if (queenAttackers) {
            return PS((isWhite? QUEEN : BQUEEN), pop_LSB(queenAttackers));
        }
        u64 kingAttackers = M42::king_attacks(square) & (isWhite ? game.board.WKing : game.board.BKing);
        if (kingAttackers) {
            return PS((isWhite? KING : BKING), pop_LSB(kingAttackers));
        }
        return PS(NO_PIECE, NO_SQUARE);
    }

    int see(bool isWhite, Game &game, const u16 &square) {
        int value = 0;

        auto ps = getSmallestAttacker(isWhite, game, square);
        if (ps.piece != NO_PIECE) {
            int pieceCaptured = game.getPieceAt(square);
            int basePiece = basePieceValue[abs(pieceCaptured)].opening;
            game.makeCapture(ps.square, square, ps.piece, pieceCaptured);
            value = max(0, basePiece  -see(!isWhite, game, square) );
            game.unmakeCapture(ps.square, square, ps.piece, pieceCaptured);
        }
        return value;
    }

    // SEE of a capture
    int captureSee(Game &game, const u32 &move) {
        if (Move::isEnPassant(move)) {
            int value = 0;
            u16 from = Move::from(move);
            u16 to = Move::to(move);
            int pieceMoved = game.whiteToMove ? PAWN : -PAWN;
            int pieceCaptured = game.whiteToMove ? -PAWN : PAWN;
            game.makeCaptureEp(from, to, pieceMoved, pieceCaptured);
            value = basePieceValue[abs(pieceCaptured)].opening - see(!game.whiteToMove, game, to);
            game.unmakeCaptureEp(from, to, pieceMoved, pieceCaptured);
            return value;
        } else {
            int value = 0;
            u16 from = Move::from(move);
            u16 to = Move::to(move);
            int pieceMoved = game.whiteToMove ? Move::pieceMoved(move) : -Move::pieceMoved(move);
            int pieceCaptured = game.whiteToMove ? -Move::pieceCaptured(move) : Move::pieceCaptured(move);
            game.makeCapture(from, to, pieceMoved, pieceCaptured);
            value = basePieceValue[abs(pieceCaptured)].opening - see(!game.whiteToMove, game, to);
            game.unmakeCapture(from, to, pieceMoved, pieceCaptured);
            return value;
        }
    }

    // SEE of a non-capture move (calculates exchange of the piece moved if it can be captured)
    int moveSee(Game &game, const u32 &move) {
        int value = 0;
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        int pieceMoved = game.whiteToMove ? Move::pieceMoved(move) : -Move::pieceMoved(move);
        game.makeMoveSimple(from, to, pieceMoved);
        value = -see(!game.whiteToMove, game, to);
        game.makeMoveSimple(to, from, pieceMoved);
        return value;
    }

    int squareSee(Game &game, const u16 &square) {
        // TODO: FIX (crashes)
        if (game.getPieceAt(square) < 0 && !game.whiteToMove) return 0;
        if (game.getPieceAt(square) > 0 && game.whiteToMove) return 0;
        if (game.getPieceAt(square) == NO_PIECE) {
            auto sm = getSmallestMover(game.whiteToMove, game, square);
            if (sm.piece == NO_PIECE) return 0;
            // Take into account promotions? -> is this the crash?
            return moveSee(game, Move::Move(sm.square, square, sm.piece, NO_PIECE, NO_PIECE, false, false, false));
        };
        return see(game.whiteToMove, game, square);
    }
}