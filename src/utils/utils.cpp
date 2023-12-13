#pragma once
#include <stdint.h>
#include <iostream>
#include <string>
using namespace std;

typedef uint64_t u64;
typedef uint32_t u32;
typedef uint16_t u16;

// Bitboards
const u64 FILE_A = 0x0101010101010101ULL;
const u64 FILE_B = FILE_A << 1;
const u64 FILE_C = FILE_A << 2;
const u64 FILE_D = FILE_A << 3;
const u64 FILE_E = FILE_A << 4;
const u64 FILE_F = FILE_A << 5;
const u64 FILE_G = FILE_A << 6;
const u64 FILE_H = FILE_A << 7;
const u64 RANK_1 = 0xFFULL;
const u64 RANK_2 = RANK_1 << 8;
const u64 RANK_3 = RANK_1 << 16;
const u64 RANK_4 = RANK_1 << 24;
const u64 RANK_5 = RANK_1 << 32;
const u64 RANK_6 = RANK_1 << 40;
const u64 RANK_7 = RANK_1 << 48;
const u64 RANK_8 = RANK_1 << 56;
const u64 FILES[] = {FILE_A, FILE_B, FILE_C, FILE_D, FILE_E, FILE_F, FILE_G, FILE_H};
const u64 RANKS[] = {RANK_1, RANK_2, RANK_3, RANK_4, RANK_5, RANK_6, RANK_7, RANK_8};
const u64 SQUARE_BB[] = {
    0x1ULL, 0x2ULL, 0x4ULL, 0x8ULL, 0x10ULL, 0x20ULL, 0x40ULL, 0x80ULL,
    0x100ULL, 0x200ULL, 0x400ULL, 0x800ULL, 0x1000ULL, 0x2000ULL, 0x4000ULL, 0x8000ULL,
    0x10000ULL, 0x20000ULL, 0x40000ULL, 0x80000ULL, 0x100000ULL, 0x200000ULL, 0x400000ULL, 0x800000ULL,
    0x1000000ULL, 0x2000000ULL, 0x4000000ULL, 0x8000000ULL, 0x10000000ULL, 0x20000000ULL, 0x40000000ULL, 0x80000000ULL,
    0x100000000ULL, 0x200000000ULL, 0x400000000ULL, 0x800000000ULL, 0x1000000000ULL, 0x2000000000ULL, 0x4000000000ULL, 0x8000000000ULL,
    0x10000000000ULL, 0x20000000000ULL, 0x40000000000ULL, 0x80000000000ULL, 0x100000000000ULL, 0x200000000000ULL, 0x400000000000ULL, 0x800000000000ULL,
    0x1000000000000ULL, 0x2000000000000ULL, 0x4000000000000ULL, 0x8000000000000ULL, 0x10000000000000ULL, 0x20000000000000ULL, 0x40000000000000ULL, 0x80000000000000ULL,
    0x100000000000000ULL, 0x200000000000000ULL, 0x400000000000000ULL, 0x800000000000000ULL, 0x1000000000000000ULL, 0x2000000000000000ULL, 0x4000000000000000ULL, 0x8000000000000000ULL
};

const u64 FILE_GH = FILE_G | FILE_H;
const u64 FILE_AB = FILE_A | FILE_B;

// useful for castling
const u16 NO_SQUARE = 1000;
const u16 H1 = 7;
const u16 A1 = 0;
const u16 H8 = 63;
const u16 A8 = 56;
const u16 E1 = 4;
const u16 G1 = 6;
const u16 C1 = 2;
const u16 E8 = 60;
const u16 G8 = 62;
const u16 C8 = 58;
const u16 F1 = 5;
const u16 F8 = 61;
const u16 D1 = 3;
const u16 D8 = 59;
const u64 FG1 = RANK_1 & (FILE_G | FILE_F);
const u64 BCD1 = RANK_1 & (FILE_B | FILE_C | FILE_D);
const u64 EFG1 = (RANK_1 & FILE_E) | FG1;
const u64 CDE1 = RANK_1 & (FILE_C | FILE_D | FILE_E);
const u64 FG8 = RANK_8 & (FILE_G | FILE_F);
const u64 BCD8 = RANK_8 & (FILE_B | FILE_C | FILE_D);
const u64 EFG8 = (RANK_8 & FILE_E) | FG8;
const u64 CDE8 = RANK_8 & (FILE_C | FILE_D | FILE_E);

const u32 NO_MOVE = 0;

// Evaluation
const int INF = 1000000000;
const int CHECKMATE = 100000000;
const int DRAW = 0;
const int NO_EVAL = INF;
const int CHECKMATE_THRESHOLD = 10000000;

// Pieces
const int NO_PIECE = 0;
const int PAWN = 1;
const int KNIGHT = 2;
const int BISHOP = 3;
const int ROOK = 4;
const int QUEEN = 5;
const int KING = 6;

const int BPAWN = -PAWN;
const int BKNIGHT = -KNIGHT;
const int BBISHOP = -BISHOP;
const int BROOK = -ROOK;
const int BQUEEN = -QUEEN;
const int BKING = -KING;

// FEN
const string START_POSITION = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

// Bitboard operations
#define set_bit(b, i) ((b) |= SQUARE_BB[i])
#define get_bit(b, i) ((b) & SQUARE_BB[i])
#define clear_bit(b, i) ((b) &= ~SQUARE_BB[i])
#define get_LSB(b) (__builtin_ctzll(b))
inline int pop_LSB(u64 &b) {
    int i = get_LSB(b);
    b &= b - 1;
    return i;
}
inline u64 set_bit_pure(u64 b, int i) {
    return b | SQUARE_BB[i];
}
inline int countSetBits(u64 n) {
    int count = 0;
    while (n) {
        n &= (n - 1);
        count++;
    }
    return count;
}

string toAlgebraic(const u16 &square) {
    string squareStr = "";
    squareStr += 'a' + (square % 8);
    squareStr += '1' + (square / 8);
    return squareStr;
}

constexpr u16 fromAlgebraic(const string &square) {
    return (square[0] - 'a') + 8 * (square[1] - '1');
}

constexpr int whiteMateIn(int moves) {
    return CHECKMATE - ((moves - 1) * 2) - 1;
}

constexpr int wlackMateIn(int moves) {
    return -CHECKMATE + ((moves - 1) * 2) + 1;
}