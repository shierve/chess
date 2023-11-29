#pragma once
#include <iostream>
#include <string>
#include <cassert>
#include "utils.cpp"
#include "zobrist/zobrist.cpp"
using namespace std;

int times = 0;

struct Board {
    u64 WPawn; u64 WKnight; u64 WBishop; u64 WRook; u64 WQueen; u64 WKing;
    u64 BPawn; u64 BKnight; u64 BBishop; u64 BRook; u64 BQueen; u64 BKing;

    u64 Black; u64 White; u64 Occupied;

    int pieces[64];

    constexpr Board(
        u64 wp, u64 wr, u64 wn, u64 wb, u64 wq, u64 wk,
        u64 bp, u64 br, u64 bn, u64 bb, u64 bq, u64 bk) :
        WPawn(wp), WRook(wr), WKnight(wn), WBishop(wb), WQueen(wq), WKing(wk),
        BPawn(bp), BRook(br), BKnight(bn), BBishop(bb), BQueen(bq), BKing(bk),
        Black(bp | br | bn | bb | bq | bk),
        White(wp | wr | wn | wb | wq | wk),
        Occupied(Black | White)
    {
        for (int i = 0; i < 64; i++) {
            pieces[i] = getPieceAtBB(i);
        }
    }

    // Board& operator=(const Board& other) {
    //     if (this != &other) {
    //         WPawn = other.WPawn;
    //         WRook = other.WRook;
    //         WKnight = other.WKnight;
    //         WBishop = other.WBishop;
    //         WQueen = other.WQueen;
    //         WKing = other.WKing;
    //         BPawn = other.BPawn;
    //         BRook = other.BRook;
    //         BKnight = other.BKnight;
    //         BBishop = other.BBishop;
    //         BQueen = other.BQueen;
    //         BKing = other.BKing;
    //         Black = other.Black;
    //         White = other.White;
    //         Occupied = other.Occupied;
    //         for (int i = 0; i < 64; i++) {
    //             pieces[i] = other.pieces[i];
    //         }
    //     }
    //     return *this;
    // }

    Board(const Board& other) {
        WPawn = other.WPawn;
        WRook = other.WRook;
        WKnight = other.WKnight;
        WBishop = other.WBishop;
        WQueen = other.WQueen;
        WKing = other.WKing;
        BPawn = other.BPawn;
        BRook = other.BRook;
        BKnight = other.BKnight;
        BBishop = other.BBishop;
        BQueen = other.BQueen;
        BKing = other.BKing;
        Black = other.Black;
        White = other.White;
        Occupied = other.Occupied;
        for (int i = 0; i < 64; i++) {
            pieces[i] = other.pieces[i];
        }
    }

    void resetCombined() {
        Black = BPawn | BRook | BKnight | BBishop | BQueen | BKing;
        White = WPawn | WRook | WKnight | WBishop | WQueen | WKing;
        Occupied = Black | White;
    }

    int getPieceAtBB(const u16 &square) const {
        if (get_bit(White, square)) {
            if (get_bit(WPawn, square)) return PAWN;
            if (get_bit(WRook, square)) return ROOK;
            if (get_bit(WKnight, square)) return KNIGHT;
            if (get_bit(WBishop, square)) return BISHOP;
            if (get_bit(WQueen, square)) return QUEEN;
            if (get_bit(WKing, square)) return KING;
        } else {
            if (get_bit(BPawn, square)) return BPAWN;
            if (get_bit(BRook, square)) return BROOK;
            if (get_bit(BKnight, square)) return BKNIGHT;
            if (get_bit(BBishop, square)) return BBISHOP;
            if (get_bit(BQueen, square)) return BQUEEN;
            if (get_bit(BKing, square)) return BKING;
        }
        return NO_PIECE;
    }

    const int& getPieceAt(const u16 &square) const {
        return pieces[square];
    }

    u64& getBitBoard(const int &piece) {
        switch (piece) {
            case PAWN: return WPawn;
            case ROOK: return WRook;
            case KNIGHT: return WKnight;
            case BISHOP: return WBishop;
            case QUEEN: return WQueen;
            case KING: return WKing;
            case BPAWN: return BPawn;
            case BROOK: return BRook;
            case BKNIGHT: return BKnight;
            case BBISHOP: return BBishop;
            case BQUEEN: return BQueen;
            case BKING: return BKing;
        }
        return Occupied;
    }
};

void setSquare(u16 square, char piece, u64 &WPawn, u64 &WRook, u64 &WKnight, u64 &WBishop, u64 &WQueen, u64 &WKing, u64 &BPawn, u64 &BRook, u64 &BKnight, u64 &BBishop, u64 &BQueen, u64 &BKing) {
    // sets a square to a piece
    switch (piece) {
        case 'P':
            set_bit(WPawn, square);
            break;
        case 'R':
            set_bit(WRook, square);
            break;
        case 'N':
            set_bit(WKnight, square);
            break;
        case 'B':
            set_bit(WBishop, square);
            break;
        case 'Q':
            set_bit(WQueen, square);
            break;
        case 'K':
            set_bit(WKing, square);
            break;
        case 'p':
            set_bit(BPawn, square);
            break;
        case 'r':
            set_bit(BRook, square);
            break;
        case 'n':
            set_bit(BKnight, square);
            break;
        case 'b':
            set_bit(BBishop, square);
            break;
        case 'q':
            set_bit(BQueen, square);
            break;
        case 'k':
            set_bit(BKing, square);
            break;
    }
}
