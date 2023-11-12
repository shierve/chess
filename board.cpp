#pragma once
#include "utils.cpp"

struct Board {
    const u64 WPawn; const u64 WRook; const u64 WKnight; const u64 WBishop;
    const u64 WQueen; const u64 WKing;
    const u64 BPawn; const u64 BRook; const u64 BKnight; const u64 BBishop;
    const u64 BQueen; const u64 BKing;

    const u64 Black; const u64 White; const u64 Occupied;

    constexpr Board(
        u64 wp, u64 wr, u64 wn, u64 wb, u64 wq, u64 wk,
        u64 bp, u64 br, u64 bn, u64 bb, u64 bq, u64 bk) :
        WPawn(wp), WRook(wr), WKnight(wn), WBishop(wb), WQueen(wq), WKing(wk),
        BPawn(bp), BRook(br), BKnight(bn), BBishop(bb), BQueen(bq), BKing(bk),
        Black(bp | br | bn | bb | bq | bk),
        White(wp | wr | wn | wb | wq | wk),
        Occupied(Black | White)
    {}

    template<bool IsWhite> u64 EnemyOrEmpty(const Board& brd) // removed _Compiletime
    {
        if constexpr (IsWhite) return ~brd.White;
        return ~brd.Black;
    }
};

struct GameState {
    Board board;
    bool whiteToMove;
    bool whiteCanCastleKingside;
    bool whiteCanCastleQueenside;
    bool blackCanCastleKingside;
    bool blackCanCastleQueenside;
    int enPassantSquare;
    int halfMoveClock;
    int fullMoveNumber;
};

struct Move {
    int from;
    int to;
    int pieceMoved;
    int pieceCaptured;
    int promotedTo;
    bool isEnPassant;

    constexpr Move(int from, int to, int pieceMoved, int pieceCaptured, int promotedTo, bool isEnPassant) :
        from(from), to(to), pieceMoved(pieceMoved), pieceCaptured(pieceCaptured), promotedTo(promotedTo),
        isEnPassant(isEnPassant)
    {}
};

