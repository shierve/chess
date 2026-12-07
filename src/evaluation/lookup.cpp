#pragma once
#include <vector>
#include "../utils/utils.cpp"
using namespace std;

struct S {
    int opening;
    int endgame;

    S(int opening, int endgame) : opening(opening), endgame(endgame) {}

    S(int score): opening(score), endgame(score) {}

    S operator+(const S &other) const {
        return S(opening + other.opening, endgame + other.endgame);
    }

    S operator-(const S &other) const {
        return S(opening - other.opening, endgame - other.endgame);
    }

    S operator*(const int &other) const {
        return S(opening * other, endgame * other);
    }

    S operator/(const int &other) const {
        return S(opening / other, endgame / other);
    }

    S operator+=(const int &other) {
        opening += other;
        endgame += other;
        return *this;
    }

    S operator-=(const int &other) {
        opening -= other;
        endgame -= other;
        return *this;
    }

    S operator+=(const S &other) {
        opening += other.opening;
        endgame += other.endgame;
        return *this;
    }

    S operator-=(const S &other) {
        opening -= other.opening;
        endgame -= other.endgame;
        return *this;
    }

    S operator=(const S &other) {
        opening = other.opening;
        endgame = other.endgame;
        return *this;
    }

    S operator=(const int &other) {
        opening = other;
        endgame = other;
        return *this;
    }

    friend ostream& operator<<(ostream& os, const S& score) {
        os << "S(" << score.opening << "," << score.endgame << ")";
        return os;
    }

    int score(const int &phase) const {
        return ((opening * (256 - phase)) + (endgame * phase)) / 256;
    }
};

const S PAWN_VALUE = S(80, 90);
const S KNIGHT_VALUE = S(300, 300);
const S BISHOP_VALUE = S(300, 310);
const S ROOK_VALUE = S(500, 550);
const S QUEEN_VALUE = S(900, 900);
const S KING_VALUE = S(10000); // High king value used to avoid capturing a king in SEE

// Piece values and tables
const S basePieceValue[7] = {0, PAWN_VALUE, KNIGHT_VALUE, BISHOP_VALUE, ROOK_VALUE, QUEEN_VALUE, KING_VALUE};

// Tables are written from black's side, indexed by square
// To access for white, mirror the rank: pawnTable[square ^ 56]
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
    30, 40, 40, 40, 40, 40, 40,  30,
    25, 30, 30, 30, 30, 30, 30, 25,
    20, 20, 20, 25, 25, 20, 20, 20,
    10, 10, 10, 10, 10, 10, 10, 10,
    5,  5,  5,  5,  5,  5,  5,  5,
    0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0
};

const int knightTable[64] = {
    -50,-40,-30,-25,-25,-30,-40,-50,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -30, 10, 15, 20, 20, 15, 10,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-20,-20,-30,-40,-50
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
    15, 20, 20, 20, 20, 20, 20, 15,
     0,  0,  0,  0,  0,  0,  0,  0,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  5,  5,  5,  5,  0,  -5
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
     20, 20,  0, -5, -5,  0, 20, 20,
     10, 25, 25,  0,  0, 10, 25, 10
};

const int kingTableEndgame[64] = {
    -10,-10,-10,-10,-10,-10,-10,-10,
    -10, -5,  0,  0,  0,  0, -5,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  5,  5, 15, 15,  5,  5,-10,
    -10,  0, 10, 15, 15, 10,  0,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  5,  5,  5,  5,  5,  5,-10,
    -10, -5, -5, -5, -5, -5, -5,-10
};

const int safetyTable[100] = {
    0,  0,   1,   2,   3,   5,   7,   9,  12,  15,
  18,  22,  26,  30,  35,  39,  44,  50,  56,  62,
  68,  75,  82,  85,  89,  97, 105, 113, 122, 131,
 140, 150, 169, 180, 191, 202, 213, 225, 237, 248,
 260, 272, 283, 295, 307, 319, 330, 342, 354, 366,
 377, 389, 401, 412, 424, 436, 448, 459, 471, 483,
 494, 500, 500, 500, 500, 500, 500, 500, 500, 500,
 500, 500, 500, 500, 500, 500, 500, 500, 500, 500,
 500, 500, 500, 500, 500, 500, 500, 500, 500, 500,
 500, 500, 500, 500, 500, 500, 500, 500, 500, 500
};

namespace Masks {
    vector<u64> whitePassedPawnMasks = vector<u64>();
    vector<u64> blackPassedPawnMasks = vector<u64>();
    vector<u64> isolatedPawnMasks = vector<u64>();
    vector<u64> whiteFrontSquaresMasks = vector<u64>();
    vector<u64> blackFrontSquaresMasks = vector<u64>();

    vector<u64> whiteKingShieldMasks = vector<u64>();
    vector<u64> blackKingShieldMasks = vector<u64>();
    vector<u64> whiteKingAttackMasks = vector<u64>();
    vector<u64> blackKingAttackMasks = vector<u64>();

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
            // Doubled pawns (front squares)
            u64 f = FILES[file];
            u64 whiteDoubledPawnMask = f;
            for (int j = rank; j >= 0; j--) {
                whiteDoubledPawnMask &= ~RANKS[j];
            }
            u64 blackDoubledPawnMask = f;
            for (int j = rank; j < 8; j++) {
                blackDoubledPawnMask &= ~RANKS[j];
            }
            whiteFrontSquaresMasks.push_back(whiteDoubledPawnMask);
            blackFrontSquaresMasks.push_back(blackDoubledPawnMask);

            // King shield masks
            u64 whiteShield = 0;
            u64 shieldFiles = 0;
            u64 whiteShieldRanks = RANKS[1] | RANKS[2];
            u64 blackShieldRanks = RANKS[6] | RANKS[5];

            if(file >= 0 && file <= 2) shieldFiles |= FILE_A | FILE_B | FILE_C;
            if(file >= 5 && file <= 7) shieldFiles |= FILE_F | FILE_G | FILE_H;

            if (rank <= 1) whiteKingShieldMasks.push_back(whiteShieldRanks & shieldFiles);
            else whiteKingShieldMasks.push_back(0);
            if (rank >= 6) blackKingShieldMasks.push_back(blackShieldRanks & shieldFiles);
            else blackKingShieldMasks.push_back(0);

            // King attack masks
            u64 adjFiles = FILES[file];
            u64 whiteFrontRanks = 0;
            u64 blackFrontRanks = 0;
            if (file > 0) adjFiles |= FILES[file - 1];
            if (file < 7) adjFiles |= FILES[file + 1];
            if (rank > 0) blackFrontRanks |= RANKS[rank - 1];
            if (rank > 1) blackFrontRanks |= RANKS[rank - 2];
            if (rank < 7) whiteFrontRanks |= RANKS[rank + 1];
            if (rank < 6) whiteFrontRanks |= RANKS[rank + 2];

            u64 blackAttackRanks = blackFrontRanks | RANKS[rank];
            u64 whiteAttackRanks = whiteFrontRanks | RANKS[rank];
            if (rank < 7) blackAttackRanks |= RANKS[rank + 1];
            if (rank > 0) whiteAttackRanks |= RANKS[rank - 1];
            whiteKingAttackMasks.push_back(whiteAttackRanks & adjFiles);
            blackKingAttackMasks.push_back(blackAttackRanks & adjFiles);
        }
    }
}

namespace Lookup {
    S whitePawnValue(const int &square) {
        return basePieceValue[PAWN] + S(
            pawnTable[square ^ 56],
            pawnTableEndgame[square ^ 56]
        );
    }
    S blackPawnValue(const int &square) {
        return basePieceValue[PAWN] + S(
            pawnTable[square],
            pawnTableEndgame[square]
        );
    }
    S whiteKnightValue(const int &square) { return basePieceValue[KNIGHT] + knightTable[square ^ 56]; }
    S blackKnightValue(const int &square) { return basePieceValue[KNIGHT] + knightTable[square]; }
    S whiteBishopValue(const int &square) { return basePieceValue[BISHOP] + bishopTable[square ^ 56]; }
    S blackBishopValue(const int &square) { return basePieceValue[BISHOP] + bishopTable[square]; }
    S whiteRookValue(const int &square) { return basePieceValue[ROOK] + rookTable[square ^ 56]; }
    S blackRookValue(const int &square) { return basePieceValue[ROOK] + rookTable[square]; }
    S whiteQueenValue(const int &square) { return basePieceValue[QUEEN] + queenTable[square ^ 56]; }
    S blackQueenValue(const int &square) { return basePieceValue[QUEEN] + queenTable[square]; }
    S whiteKingValue(const int &square) {
        return S(
            kingTable[square ^ 56],
            kingTableEndgame[square ^ 56]
        );
    }
    S blackKingValue(const int &square) {
        return S(
            kingTable[square],
            kingTableEndgame[square]
        );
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
            return (Masks::whiteFrontSquaresMasks[square] & friendlyPawns);
        }
        return (Masks::blackFrontSquaresMasks[square] & friendlyPawns);
    }

    template<bool isWhite>
    u64& frontSquares(const u16 &square) {
        if constexpr (isWhite) {
            return Masks::whiteFrontSquaresMasks[square];
        }
        return Masks::blackFrontSquaresMasks[square];
    }

    template<bool isWhite>
    int pawnsShield(const u16 &square, const u64 &friendlyPawns) {
        if constexpr (isWhite) {
            return countSetBits(Masks::whiteKingShieldMasks[square] & friendlyPawns);
        } else {
            return countSetBits(Masks::blackKingShieldMasks[square] & friendlyPawns);
        }
    }

    template<bool isWhite>
    u64 kingRing(const u16 &square) {
        if constexpr (isWhite) {
            return Masks::whiteKingAttackMasks[square];
        } else {
            return Masks::blackKingAttackMasks[square];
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
        if (!(friendlyPawns & FILES[file])) open += 2;
        return open;
    }

    S pieceValue(const int &piece, const int &square) {
        switch (piece) {
            case PAWN:
                return whitePawnValue(square);
            case KNIGHT:
                return whiteKnightValue(square);
            case BISHOP:
                return whiteBishopValue(square);
            case ROOK:
                return whiteRookValue(square);
            case QUEEN:
                return whiteQueenValue(square);
            case KING:
                return whiteKingValue(square);
            case BPAWN:
                return blackPawnValue(square);
            case BKNIGHT:
                return blackKnightValue(square);
            case BBISHOP:
                return blackBishopValue(square);
            case BROOK:
                return blackRookValue(square);
            case BQUEEN:
                return blackQueenValue(square);
            case BKING:
                return blackKingValue(square);
            default:
                return 0;
        }
    }

    int kingSafetyByWeight(const int &weight) {
        return safetyTable[weight];
    }
}
