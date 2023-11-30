#pragma once
#include <thread>
#include <condition_variable>
#include <vector>
#include <algorithm>
#include "zobrist/transpositiontable.cpp"
#include "board.cpp"
#include "movegen.cpp"
#include "lookup.cpp"
#include "game.cpp"
using namespace std;

struct Evaluation {
    int score;
    u32 bestMove;

    Evaluation(int score, u32 bestMove) : score(score), bestMove(bestMove) {}
};

void onlyMovesTo(vector<u32> &moves, const u16 &to) {
    for (int i = moves.size() - 1; i >= 0; i--) {
        if (Move::to(moves[i]) != to) {
            moves.erase(moves.begin() + i);
        }
    }
}

bool isKillerMove(const u32 &move, const vector<u32> &killerMoves) {
    if (killerMoves.size() > 0 && killerMoves[0] == move) return true;
    if (killerMoves.size() > 1 && killerMoves[1] == move) return true;
    return false;
}

int partition(vector<u32> &moves, vector<int> &ratings, int low, int high) {
    int pivot = ratings[high];
    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (ratings[j] > pivot) {
            i++;
            swap(ratings[i], ratings[j]);
            swap(moves[i], moves[j]);
        }
    }
    swap(ratings[i + 1], ratings[high]);
    swap(moves[i + 1], moves[high]);
    return i + 1;
}

void quicksort(vector<u32> &moves, vector<int> &ratings, int low, int high) {
    if (low < high) {
        int pivot = partition(moves, ratings, low, high);
        quicksort(moves, ratings, low, pivot - 1);
        quicksort(moves, ratings, pivot + 1, high);
    }
}

const int WINNING_CAPTURE = 2000;
const int LOSING_CAPTURE = 500;

void orderMoves(vector<u32> &moves, const Game &game, const u16 &lastSquare = NO_SQUARE, const u32 &bestMove = NO_MOVE, const vector<u32> &killerMoves = {}) {
    vector<int> ratings;
    u64 enemyPawnSees = pawnSees(game.whiteToMove, game.whiteToMove ? game.board.BPawn : game.board.WPawn);
    u64 enemySees = game.whiteToMove ?
        seesNoPawn(game.board.BKnight, game.board.BBishop, game.board.BRook, game.board.BQueen, game.board.BKing, game.board.Occupied) :
        seesNoPawn(game.board.WKnight, game.board.WBishop, game.board.WRook, game.board.WQueen, game.board.WKing, game.board.Occupied);

    for (auto move : moves) {
        int rating = 0;
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        int pieceMoved = Move::pieceMoved(move);
        int pieceCaptured = Move::pieceCaptured(move);
        if (move == bestMove) {
            ratings.push_back(100000);
            continue;
        }
        if (isKillerMove(move, killerMoves)) {
            rating += 10000;
        }
        if (pieceCaptured != NO_PIECE) {
            int delta = basePieceValue[pieceCaptured] - basePieceValue[pieceMoved];
            if (to == lastSquare) {
                rating += 1000;
            }
            if (SQUARE_BB[to] & (enemyPawnSees | enemySees)) {
                rating += (delta > 0 ? WINNING_CAPTURE : LOSING_CAPTURE) + delta;
            } else {
                rating += WINNING_CAPTURE + delta;
            }
        }
        if (pieceMoved == PAWN) {
            if (Move::promotedTo(move) == QUEEN) {
                rating += 10000;
            }
        } else if (pieceMoved == KING) {
            if (abs(to - from) == 2) {
                rating += 500;
            }
        } else {
            int fromScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, from);
            int toScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, to);
            rating += toScore - fromScore;

            if (SQUARE_BB[to] & enemyPawnSees) {
                rating -= 50;
            } else if (SQUARE_BB[to] & enemySees) {
                rating -= 25;
            }
            rating += 50;
        }
        ratings.push_back(rating);
    }
    quicksort(moves, ratings, 0, moves.size() - 1);
}

void orderCaptures(vector<u32> &moves, const Game &game, const u16 &lastSquare, const u32 &bestMove = NO_MOVE) {
    vector<int> ratings;
    u64 enemyPawnSees = pawnSees(game.whiteToMove, game.whiteToMove ? game.board.BPawn : game.board.WPawn);
    u64 enemySees = game.whiteToMove ?
        seesNoPawn(game.board.BKnight, game.board.BBishop, game.board.BRook, game.board.BQueen, game.board.BKing, game.board.Occupied) :
        seesNoPawn(game.board.WKnight, game.board.WBishop, game.board.WRook, game.board.WQueen, game.board.WKing, game.board.Occupied);

    for (auto move : moves) {
        int rating = 0;
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        int pieceMoved = Move::pieceMoved(move);
        int pieceCaptured = Move::pieceCaptured(move);
        if (move == bestMove) {
            ratings.push_back(100000);
            continue;
        }
        int delta = basePieceValue[pieceCaptured] - basePieceValue[pieceMoved];
        if (to == lastSquare) {
            rating += 1000;
        }
        if (SQUARE_BB[to] & (enemyPawnSees | enemySees)) {
            rating += (delta > 0 ? WINNING_CAPTURE : LOSING_CAPTURE) + delta;
        } else {
            rating += WINNING_CAPTURE + delta;
        }

        if (pieceMoved == PAWN) {
            if (Move::promotedTo(move) == QUEEN) {
                rating += 10000;
            }
        } else if (pieceMoved == KING) {
        } else {
            int fromScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, from);
            int toScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, to);
            rating += toScore - fromScore;

            if (SQUARE_BB[to] & enemyPawnSees) {
                rating -= 50;
            } else if (SQUARE_BB[to] & enemySees) {
                rating -= 25;
            }
            rating += 50;
        }
        ratings.push_back(rating);
    }
    quicksort(moves, ratings, 0, moves.size() - 1);
}

template <bool white>
int winEval(const Board &board) {
    // TODO: add more winning endgames
    if constexpr (white) {
        if (board.BPawn) return 0;
        if (board.WQueen) return 1000;
        if (board.WRook) return 1000;
        return 0;
    } else {
        if (board.WPawn) return 0;
        if (board.BQueen) return 1000;
        if (board.BRook) return 1000;
        return 0;
    }
}

const int pawnPhase = 0;
const int knightPhase = 1;
const int bishopPhase = 1;
const int rookPhase = 2;
const int queenPhase = 4;
const int totalPhase = pawnPhase * 16 + knightPhase * 4 + bishopPhase * 4 + rookPhase * 4 + queenPhase * 2;

int staticEvaluation(const Board &board) {
    int phase = totalPhase;
    // phase -= countSetBits(board.WPawn | board.BPawn) * pawnPhase;
    phase -= countSetBits(board.WKnight | board.BKnight) * knightPhase;
    phase -= countSetBits(board.WBishop | board.BBishop) * bishopPhase;
    phase -= countSetBits(board.WRook | board.BRook) * rookPhase;
    phase -= countSetBits(board.WQueen | board.BQueen) * queenPhase;
    phase = (phase * 256 + (totalPhase / 2)) / totalPhase;

    int whiteBaseScore = 0;
    int blackBaseScore = 0;
    int whiteMobilityScore = 0;
    int blackMobilityScore = 0;
    int whitePawnScore = 0;
    int blackPawnScore = 0;

    u64 wKnight = board.WKnight;
    while (wKnight) {
        int square = pop_LSB(wKnight);
        whiteBaseScore += Lookup::whiteKnightValue(square);
        int moves = countSetBits(M42::knight_attacks(square) & ~board.White);
        whiteMobilityScore += moves * 5;
    }
    u64 wBishop = board.WBishop;
    while (wBishop) {
        int square = pop_LSB(wBishop);
        whiteBaseScore += Lookup::whiteBishopValue(square);
        int moves = countSetBits(M42::bishop_attacks(square, board.Occupied) & ~board.White);
        whiteMobilityScore += moves * 5;
    }
    u64 wRook = board.WRook;
    while (wRook) {
        int square = pop_LSB(wRook);
        whiteBaseScore += Lookup::whiteRookValue(square);
        int moves = countSetBits(M42::rook_attacks(square, board.Occupied) & ~board.White);
        whiteMobilityScore += moves * 5;
        bool isOnOpenFile = (board.WPawn & FILES[square % 8]) == 0;
        if (isOnOpenFile) whiteMobilityScore += 10;
    }
    u64 wQueen = board.WQueen;
    while (wQueen) {
        int square = pop_LSB(wQueen);
        whiteBaseScore += Lookup::whiteQueenValue(square);
        int moves = countSetBits(M42::queen_attacks(square, board.Occupied));
        whiteMobilityScore += moves;
    }

    if (whiteBaseScore < 100) {
        blackBaseScore += winEval<false>(board);
    }

    u64 bKnight = board.BKnight;
    while (bKnight) {
        int square = pop_LSB(bKnight);
        blackBaseScore += Lookup::blackKnightValue(square);
        int moves = countSetBits(M42::knight_attacks(square) & ~board.Black);
        blackMobilityScore += moves * 5;
    }
    u64 bBishop = board.BBishop;
    while (bBishop) {
        int square = pop_LSB(bBishop);
        blackBaseScore += Lookup::blackBishopValue(square);
        int moves = countSetBits(M42::bishop_attacks(square, board.Occupied) & ~board.Black);
        blackMobilityScore += moves * 5;
    }
    u64 bRook = board.BRook;
    while (bRook) {
        int square = pop_LSB(bRook);
        blackBaseScore += Lookup::blackRookValue(square);
        int moves = countSetBits(M42::rook_attacks(square, board.Occupied) & ~board.Black);
        blackMobilityScore += moves * 5;
        bool isOnOpenFile = (board.BPawn & FILES[square % 8]) == 0;
        if (isOnOpenFile) blackMobilityScore += 10;
    }
    u64 bQueen = board.BQueen;
    while (bQueen) {
        int square = pop_LSB(bQueen);
        blackBaseScore += Lookup::blackQueenValue(square);
        int moves = countSetBits(M42::queen_attacks(square, board.Occupied));
        blackMobilityScore += moves;
    }

    if (blackBaseScore < 100) {
        whiteBaseScore += winEval<true>(board);
    }

    u64 wPawn = board.WPawn;
    u64 bPawn = board.BPawn;
    u64 pawns = wPawn | bPawn;

    int wOpeningScore = 0;
    int wEndgameScore = 0;
    int bOpeningScore = 0;
    int bEndgameScore = 0;
    while (wPawn) {
        int square = pop_LSB(wPawn);
        wOpeningScore += Lookup::whitePawnValue<false>(square);
        wEndgameScore += Lookup::whitePawnValue<true>(square);
        // Pawn structure
        bool isPassed = Lookup::isPassedPawn<true>(square, board.BPawn);
        bool isIsolated = Lookup::isIsolatedPawn(square, board.WPawn);
        bool isDoubled = Lookup::isDoubledPawn<true>(square, board.WPawn);
        if (isPassed) {
            wOpeningScore += 20;
            wEndgameScore += 35;
        }
        if (isIsolated) whitePawnScore -= 15;
        if (isDoubled) whitePawnScore -= 15;
    }
    while (bPawn) {
        int square = pop_LSB(bPawn);
        bOpeningScore += Lookup::blackPawnValue<false>(square);
        bEndgameScore += Lookup::blackPawnValue<true>(square);
        // Pawn structure
        bool isPassed = Lookup::isPassedPawn<false>(square, board.WPawn);
        bool isIsolated = Lookup::isIsolatedPawn(square, board.BPawn);
        bool isDoubled = Lookup::isDoubledPawn<false>(square, board.BPawn);
        if (isPassed) {
            bOpeningScore += 20;
            bEndgameScore += 35;
        }
        if (isIsolated) blackPawnScore -= 15;
        if (isDoubled) blackPawnScore -= 15;
    }

    {
        int whiteKingSquare = get_LSB(board.WKing);
        wOpeningScore += Lookup::whiteKingValue<false>(whiteKingSquare);
        wEndgameScore += Lookup::whiteKingValue<true>(whiteKingSquare);
        int blackKingSquare = get_LSB(board.BKing);
        bOpeningScore += Lookup::blackKingValue<false>(blackKingSquare);
        bEndgameScore += Lookup::blackKingValue<true>(blackKingSquare);

        // King safety
        int whiteKingVision = countSetBits(M42::queen_attacks(whiteKingSquare, board.White));
        int blackKingVision = countSetBits(M42::queen_attacks(blackKingSquare, board.Black));
        wOpeningScore -= whiteKingVision * 10;
        bOpeningScore -= blackKingVision * 10;

        // Pawn shield, open files
        int whiteKingShield = 0;
        int blackKingShield = 0;
        whiteKingShield += Lookup::pawnsAroundKing(whiteKingSquare, board.WPawn) * 20;
        blackKingShield += Lookup::pawnsAroundKing(blackKingSquare, board.BPawn) * 20;
        whiteKingShield -= Lookup::openFilesAround(whiteKingSquare, board.WPawn) * 45;
        blackKingShield -= Lookup::openFilesAround(blackKingSquare, board.BPawn) * 45;

        wOpeningScore += whiteKingShield;
        bOpeningScore += blackKingShield;
    }

    int openingScore = (whiteBaseScore + whitePawnScore + whiteMobilityScore + wOpeningScore) - (blackBaseScore + blackPawnScore + blackMobilityScore + bOpeningScore);
    int endgameScore = (whiteBaseScore + whitePawnScore + whiteMobilityScore + wEndgameScore) - (blackBaseScore + blackPawnScore + blackMobilityScore + bEndgameScore);

    return ((openingScore * (256 - phase)) + (endgameScore * phase)) / 256;
}

bool insufficientMaterial(const Board &board) {
    if (board.WPawn || board.BPawn) return false;
    if (board.WRook || board.BRook) return false;
    if (board.BQueen || board.WQueen) return false;
    if (board.WKnight && board.WBishop) return false;
    if (board.BKnight && board.BBishop) return false;
    int wBishops = countSetBits(board.WBishop);
    int bBishops = countSetBits(board.BBishop);
    if (wBishops > 1 || bBishops > 1) return false; // TODO: check if they are different color? very weird case -> requires promoting to bishop
    
    int wKnights = countSetBits(board.WKnight);
    int bKnights = countSetBits(board.BKnight);
    // 2 knights vs king + minor piece
    if (wKnights > 1 && (board.BBishop || board.BKnight)) return false;
    if (bKnights > 1 && (board.WBishop || board.WKnight)) return false;

    // 2+ knights
    if (wKnights > 2 || bKnights > 2) return false;

    return true; 
}

// Evaluates if there is too little material to apply null move pruning
bool noNullMove(const Board &board, const bool &white) {
    if (white) {
        int totalPieces = countSetBits(board.WKnight | board.WBishop | board.WRook | board.WQueen);
        if (totalPieces <= 2) return true;
        return false;
    } else {
        int totalPieces = countSetBits(board.BKnight | board.BBishop | board.BRook | board.BQueen);
        if (totalPieces <= 2) return true;
        return false;
    }
}

bool noDelta(const Board &board) {
    int totalPiecesW = countSetBits(board.WKnight | board.WBishop | board.WRook | board.WQueen);
    int totalPiecesB = countSetBits(board.BKnight | board.BBishop | board.BRook | board.BQueen);
    if (totalPiecesW <= 3) return true;
    if (totalPiecesB <= 3) return true;
    return false;
}

bool isQuietMove(const u32 &move, const bool &white, const Board &board) {
    u16 pieceMoved = Move::pieceMoved(move);
    u16 pieceCaptured = Move::pieceCaptured(move);
    if (pieceCaptured) return false;
    if (pieceMoved == PAWN) {
        if (Move::promotedTo(move) != NO_PIECE) return false;
        u16 to = Move::to(move);
        u64 toBit = 1ULL << to;
        if (pawnSees(white, toBit) & board.BKing) return false;
        return true;
    }
    if (pieceMoved == KNIGHT) {
        u16 to = Move::to(move);
        if (M42::knight_attacks(to) & board.BKing) return false;
        return true;
    }
    if (pieceMoved == BISHOP) {
        u16 to = Move::to(move);
        if (M42::bishop_attacks(to, board.Occupied) & board.BKing) return false;
        return true;
    }
    if (pieceMoved == ROOK) {
        u16 to = Move::to(move);
        if (M42::rook_attacks(to, board.Occupied) & board.BKing) return false;
        return true;
    }
    if (pieceMoved == QUEEN) {
        u16 to = Move::to(move);
        if (M42::queen_attacks(to, board.Occupied) & board.BKing) return false;
        return true;
    }
    return true;
}
