#pragma once
#include <stdint.h>

typedef uint64_t u64;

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

const u64 FILE_GH = FILE_G | FILE_H;
const u64 FILE_AB = FILE_A | FILE_B;

// useful for castling
const int NO_SQUARE = -1;
const int H1 = 7;
const int A1 = 0;
const int H8 = 63;
const int A8 = 56;
const int E1 = 4;
const int G1 = 6;
const int C1 = 2;
const int E8 = 60;
const int G8 = 62;
const int C8 = 58;
const int F1 = 5;
const int F8 = 61;
const int D1 = 3;
const int D8 = 59;
const u64 FG1 = RANK_1 & (FILE_G | FILE_F);
const u64 BCD1 = RANK_1 & (FILE_B | FILE_C | FILE_D);
const u64 EFG1 = (RANK_1 & FILE_E) | FG1;
const u64 CDE1 = RANK_1 & (FILE_C | FILE_D | FILE_E);
const u64 FG8 = RANK_8 & (FILE_G | FILE_F);
const u64 BCD8 = RANK_8 & (FILE_B | FILE_C | FILE_D);
const u64 EFG8 = (RANK_8 & FILE_E) | FG8;
const u64 CDE8 = RANK_8 & (FILE_C | FILE_D | FILE_E);

const int PAWN_VALUE = 100;
const int KNIGHT_VALUE = 300;
const int BISHOP_VALUE = 300;
const int ROOK_VALUE = 500;
const int QUEEN_VALUE = 900;

// Pieces
const int WHITE_PIECE = 10;
const int BLACK_PIECE = -10;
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

// Bitboard operations
#define set_bit(b, i) ((b) |= (1ULL << i))
#define get_bit(b, i) ((b) & (1ULL << i))
#define clear_bit(b, i) ((b) &= ~(1ULL << i))
#define get_LSB(b) (__builtin_ctzll(b))
inline int pop_LSB(u64 &b) {
    int i = get_LSB(b);
    b &= b - 1;
    return i;
}
inline u64 set_bit_pure(u64 b, int i) {
    return b | (1ULL << i);
}