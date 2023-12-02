#pragma once
#include <vector>
#include "../utils/utils.cpp"
using namespace std;

const int PAWN_VALUE = 100;
const int KNIGHT_VALUE = 300;
const int BISHOP_VALUE = 300;
const int ROOK_VALUE = 500;
const int QUEEN_VALUE = 900;
const int KING_VALUE = 0;

// Piece values and tables
const int basePieceValue[7] = {0, PAWN_VALUE, KNIGHT_VALUE, BISHOP_VALUE, ROOK_VALUE, QUEEN_VALUE, KING_VALUE};

// The following works because the table is symmetric
// To access for white: pawnTable[63-square]
// To access for black: pawnTable[square]
const int pawnTable[64] = {
    0,  0,  0,  0,  0,  0,  0,  0,
    20, 20, 20, 25, 25, 20, 20, 20,
    10, 10, 20, 20, 20, 20, 10, 10,
    5,  5, 10, 25, 25, 10,  5,  5,
    0,  0,  0, 20, 20,  0,  0,  0,
    5, -5, -5,  0,  0, -5, -5,  5,
    5, 10, 10,-20,-20, 10, 10,  5,
    0,  0,  0,  0,  0,  0,  0,  0
};

const int pawnTableEndgame[64] = {
    0,  0,  0,  0,  0,  0,  0,  0,
    40, 50, 50, 50, 50, 50, 50,  40,
    30, 35, 35, 35, 35, 35, 35, 30,
    20, 20, 20, 20, 20, 20, 20, 20,
    10, 10, 10, 10, 10, 10, 10, 10,
    5,  5,  5,  5,  5,  5,  5,  5,
    0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0
};

const int knightTable[64] = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -30, 10, 15, 20, 20, 15, 10,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50
};

const int bishopTable[64] = {
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  5,  5, 10, 10,  5,  5,-10,
    -10,  0, 10, 10, 10, 10,  0,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  5,  0,  0,  0,  0,  5,-10,
    -20,-10,-10,-10,-10,-10,-10,-20
};

const int rookTable[64] = {
     0,  0,  0,  0,  0,  0,  0,  0,
    10, 15, 15, 15, 15, 15, 15, 10,
     0,  0,  0,  0,  0,  0,  0,  0,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -10,  0,  5,  5,  5,  5,  0,  -10
};

const int queenTable[64] = {
    -20,-10,-10, -5, -5,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5,  5,  5,  5,  0,-10,
    -5,  0,  5,  5,  5,  5,  0, -5,
    0,  0,  5,  5,  5,  5,  0, -5,
    -10,  5,  5,  5,  5,  5,  0,-10,
    -10,  0,  5,  0,  0,  0,  0,-10,
    -20,-10,-10, -5, -5,-10,-10,-20
};

const int kingTable[64] = {
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -20,-30,-30,-40,-40,-30,-30,-20,
    -10,-20,-20,-20,-20,-20,-20,-10,
    20, 20, -5, -5, -5, -5, 20, 20,
    20, 40, 25,  0,  0, 10, 40, 20
};

const int kingTableEndgame[64] = {
    -10,-10,-10,-10,-10,-10,-10,-10,
    -10, -5,  0,  0,  0,  0, -5,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  5,  5, 15, 15,  5,  5,-10,
    -10,  0, 10, 15, 15, 10,  0,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  5,  0,  5,  5,  0,  5,-10,
    -10, -5, -5, -5, -5, -5, -5,-10
};

namespace Masks {
    vector<u64> whitePassedPawnMasks = vector<u64>();
    vector<u64> blackPassedPawnMasks = vector<u64>();
    vector<u64> isolatedPawnMasks = vector<u64>();
    vector<u64> whiteDoubledPawnMasks = vector<u64>();
    vector<u64> blackDoubledPawnMasks = vector<u64>();

    vector<u64> whiteKingShieldMasks = vector<u64>();
    vector<u64> blackKingShieldMasks = vector<u64>();

    void init() {
        for (int i = 0; i < 64; i++) {
            int file = i % 8;
            int rank = i / 8;

            // Passed pawns
            u64 threeFiles = 0;
            if (file == 0) threeFiles = FILE_A | FILE_B;
            else if (file == 7) threeFiles = FILE_G | FILE_H;
            else threeFiles = FILES[file - 1] | FILES[file] | FILES[file + 1];
            u64 whitePassedPawnMask = threeFiles;
            for (int j = rank; j >= 0; j--) {
                whitePassedPawnMask &= ~RANKS[j];
            }
            u64 blackPassedPawnMask = threeFiles;
            for (int j = rank; j < 8; j++) {
                blackPassedPawnMask &= ~RANKS[j];
            }
            whitePassedPawnMasks.push_back(whitePassedPawnMask);
            blackPassedPawnMasks.push_back(blackPassedPawnMask);
            // Isolated pawns
            u64 isolatedPawnMask = ~FILES[file] & threeFiles;
            isolatedPawnMasks.push_back(isolatedPawnMask);
            // Doubled pawns
            u64 f = FILES[file];
            u64 whiteDoubledPawnMask = f;
            for (int j = rank; j >= 0; j--) {
                whiteDoubledPawnMask &= ~RANKS[j];
            }
            u64 blackDoubledPawnMask = f;
            for (int j = rank; j < 8; j++) {
                blackDoubledPawnMask &= ~RANKS[j];
            }
            whiteDoubledPawnMasks.push_back(whiteDoubledPawnMask);
            blackDoubledPawnMasks.push_back(blackDoubledPawnMask);

            // King shield masks
            u64 whiteShield = 0;
            u64 shieldFiles = FILES[file];
            u64 whiteShieldRanks = 0;
            u64 blackShieldRanks = 0;

            if (file > 0) shieldFiles |= FILES[file - 1];
            if (file < 7) shieldFiles |= FILES[file + 1];

            if (rank > 0) blackShieldRanks |= RANKS[rank - 1];
            if (rank > 1) blackShieldRanks |= RANKS[rank - 2];
            if (rank < 7) whiteShieldRanks |= RANKS[rank + 1];
            if (rank < 6) whiteShieldRanks |= RANKS[rank + 2];
            
            whiteKingShieldMasks.push_back(whiteShieldRanks & shieldFiles);
            blackKingShieldMasks.push_back(blackShieldRanks & shieldFiles);
        }
    }
}

namespace Lookup {
    template <bool endgame>
    int whitePawnValue(const int &square) {
        if constexpr (endgame) return basePieceValue[PAWN] + pawnTableEndgame[63 - square];
        return basePieceValue[PAWN] + pawnTable[63 - square];
    }
    template <bool endgame>
    int blackPawnValue(const int &square) {
        if constexpr (endgame) return basePieceValue[PAWN] + pawnTableEndgame[square];
        return basePieceValue[PAWN] + pawnTable[square];
    }
    int whiteKnightValue(const int &square) { return basePieceValue[KNIGHT] + knightTable[63 - square]; }
    int blackKnightValue(const int &square) { return basePieceValue[KNIGHT] + knightTable[square]; }
    int whiteBishopValue(const int &square) { return basePieceValue[BISHOP] + bishopTable[63 - square]; }
    int blackBishopValue(const int &square) { return basePieceValue[BISHOP] + bishopTable[square]; }
    int whiteRookValue(const int &square) { return basePieceValue[ROOK] + rookTable[63 - square]; }
    int blackRookValue(const int &square) { return basePieceValue[ROOK] + rookTable[square]; }
    int whiteQueenValue(const int &square) { return basePieceValue[QUEEN] + queenTable[63 - square]; }
    int blackQueenValue(const int &square) { return basePieceValue[QUEEN] + queenTable[square]; }
    template <bool endgame>
    int whiteKingValue(const int &square) {
        if constexpr (endgame) return basePieceValue[KING] + kingTableEndgame[63 - square];
        return kingTable[63 - square];
    }
    template <bool endgame>
    int blackKingValue(const int &square) {
        if constexpr (endgame) return basePieceValue[KING] + kingTableEndgame[square];
        return kingTable[square];
    }

    bool isIsolatedPawn(const u16 &square, const u64 &friendlyPawns) {
        return !(Masks::isolatedPawnMasks[square] & friendlyPawns);
    }

    template<bool isWhite>
    bool isPassedPawn(const u16 &square, const u64 &enemyPawns) {
        if constexpr (isWhite) {
            return !(Masks::whitePassedPawnMasks[square] & enemyPawns);
        }
        return !(Masks::blackPassedPawnMasks[square] & enemyPawns);
    }

    template<bool isWhite>
    bool isDoubledPawn(const u16 &square, const u64 &friendlyPawns) {
        if constexpr (isWhite) {
            return (Masks::whiteDoubledPawnMasks[square] & friendlyPawns);
        }
        return (Masks::blackDoubledPawnMasks[square] & friendlyPawns);
    }

    template<bool isWhite>
    int pawnsShield(const u16 &square, const u64 &friendlyPawns) {
        if constexpr (isWhite) {
            return countSetBits(Masks::whiteKingShieldMasks[square] & friendlyPawns);
        } else {
            return countSetBits(Masks::blackKingShieldMasks[square] & friendlyPawns);
        }
    }

    int openFilesAround(const u16 &square, const u64 &friendlyPawns) {
        int file = square % 8;
        int open = 0;
        if (file > 0)  {
            if (!(friendlyPawns & FILES[file - 1])) open++;
        }
        if (file < 7) {
            if (!(friendlyPawns & FILES[file + 1])) open++;
        }
        if (!(friendlyPawns & FILES[file])) open++;
        return open;
    }

    int pieceValue(const int &piece, const int &square) {
        switch (piece) {
            case PAWN:
                return whitePawnValue<false>(square);
            case KNIGHT:
                return whiteKnightValue(square);
            case BISHOP:
                return whiteBishopValue(square);
            case ROOK:
                return whiteRookValue(square);
            case QUEEN:
                return whiteQueenValue(square);
            case KING:
                return whiteKingValue<false>(square);
            case BPAWN:
                return blackPawnValue<false>(square);
            case BKNIGHT:
                return blackKnightValue(square);
            case BBISHOP:
                return blackBishopValue(square);
            case BROOK:
                return blackRookValue(square);
            case BQUEEN:
                return blackQueenValue(square);
            case BKING:
                return blackKingValue<false>(square);
            default:
                return 0;
        }
    }
}
