#pragma once
#include <stdint.h>

typedef uint64_t u64;

const u64 FILE_A = 0x8080808080808080ULL;
const u64 FILE_B = FILE_A >> 1;
const u64 FILE_C = FILE_A >> 2;
const u64 FILE_D = FILE_A >> 3;
const u64 FILE_E = FILE_A >> 4;
const u64 FILE_F = FILE_A >> 5;
const u64 FILE_G = FILE_A >> 6;
const u64 FILE_H = FILE_A >> 7;
const u64 RANK_1 = 0xFF00000000000000ULL;
const u64 RANK_2 = RANK_1 >> 8;
const u64 RANK_3 = RANK_1 >> 16;
const u64 RANK_4 = RANK_1 >> 24;
const u64 RANK_5 = RANK_1 >> 32;
const u64 RANK_6 = RANK_1 >> 40;
const u64 RANK_7 = RANK_1 >> 48;
const u64 RANK_8 = RANK_1 >> 56;

const u64 FILE_GH = FILE_G | FILE_H;
const u64 FILE_AB = FILE_A | FILE_B;


#define set_bit(b, i) ((b) |= (0x8000000000000000ULL >> i))
#define get_bit(b, i) ((b) & (0x8000000000000000ULL >> i))
#define clear_bit(b, i) ((b) &= ~(0x8000000000000000ULL >> i))
#define get_LSB(b) (__builtin_ctzll(b))
inline int pop_LSB(u64 &b) {
    int i = get_LSB(b);
    b &= b - 1;
    return i;
}

// Board representation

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
};

struct Move {
    int from;
    int to;
    int pieceMoved;
    int pieceCaptured; // could combine into one int
    int promotedTo;
};

