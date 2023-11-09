#pragma once
#include <vector>
#include "board.cpp"

vector<Move> getMoves(GameState game) {
    vector<Move> allMoves;
    u64 pawns = game.whiteToMove ? game.board.WPawn : game.board.BPawn;
    u64 knights = game.whiteToMove ? game.board.WKnight : game.board.BKnight;
    u64 bishops = game.whiteToMove ? game.board.WBishop : game.board.BBishop;
    u64 rooks = game.whiteToMove ? game.board.WRook : game.board.BRook;
    u64 queens = game.whiteToMove ? game.board.WQueen : game.board.BQueen;
    u64 king = game.whiteToMove ? game.board.WKing : game.board.BKing;
    u64 enemy = game.whiteToMove ? game.board.Black : game.board.White;
    // pawns
    while(pawns) {
        int from = pop_LSB(pawns);
        u64 moves = pawnMoves<true>(from, game.board.Occupied);
        u64 captures = pawnCaptures<true>(from, enemy);
        // TODO: handle en passant
        while(moves) {
            int to = pop_LSB(moves);
            allMoves.push_back(Move{from, to, 0});
        }
    }
    // knights
    // bishops
    // rooks
    // queens
    // king
}
