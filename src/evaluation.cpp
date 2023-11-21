#pragma once
#include <thread>
#include <condition_variable>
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

void orderMoves(vector<u32> &moves, u32 bestMove = NO_MOVE) {
    vector<u32> promotions;
    vector<u32> highValueCaptures;
    vector<u32> pawnCaptures;
    vector<u32> otherCaptures;
    vector<u32> otherMoves;
    vector<u32> kingMoves;
    bool bestMoveFound = false;
    for (u32 move : moves) {
        if (move == bestMove) {
            bestMoveFound = true;
            continue;
        }
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        u16 pieceMoved = Move::pieceMoved(move);
        u16 pieceCaptured = Move::pieceCaptured(move);
        if (Move::promotedTo(move) != NO_PIECE) {
            promotions.push_back(move);
            continue;
        }
        if (pieceCaptured != NO_PIECE) {
            if (basePieceValue[pieceCaptured] - basePieceValue[pieceMoved] > 0) {
                highValueCaptures.push_back(move);
            } else if (pieceMoved == PAWN && pieceCaptured == PAWN) {
                pawnCaptures.push_back(move);
            } else {
                otherCaptures.push_back(move);
            }
        } else {
            if (pieceMoved == KING) kingMoves.push_back(move);
            else otherMoves.push_back(move);
        }
    }
    moves.clear();
    if (bestMoveFound) {
        moves.push_back(bestMove);
    }
    moves.insert(moves.end(), promotions.begin(), promotions.end());
    moves.insert(moves.end(), highValueCaptures.begin(), highValueCaptures.end());
    moves.insert(moves.end(), pawnCaptures.begin(), pawnCaptures.end());
    moves.insert(moves.end(), otherCaptures.begin(), otherCaptures.end());
    moves.insert(moves.end(), otherMoves.begin(), otherMoves.end());
    moves.insert(moves.end(), kingMoves.begin(), kingMoves.end());
}

void orderCaptures(vector<u32> &moves, u32 bestMove = NO_MOVE) {
    vector<u32> highValueCaptures;
    vector<u32> pawnCaptures;
    vector<u32> otherCaptures;

    bool bestMoveFound = false;
    for (u32 move : moves) {
        if (move == bestMove) {
            bestMoveFound = true;
            continue;
        }
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        u16 pieceMoved = Move::pieceMoved(move);
        u16 pieceCaptured = Move::pieceCaptured(move);
        if (basePieceValue[pieceCaptured] - basePieceValue[pieceMoved] > 0) {
            highValueCaptures.push_back(move);
        } else if (pieceMoved == PAWN && pieceCaptured == PAWN) {
            pawnCaptures.push_back(move);
        } else {
            otherCaptures.push_back(move);
        }
    }
    moves.clear();
    if (bestMoveFound) {
        moves.push_back(bestMove);
    }
    moves.insert(moves.end(), highValueCaptures.begin(), highValueCaptures.end());
    moves.insert(moves.end(), pawnCaptures.begin(), pawnCaptures.end());
    moves.insert(moves.end(), otherCaptures.begin(), otherCaptures.end());
}

int staticEvaluation(Board board, int moveSize = 0) {
    int whiteBaseScore = 0;
    int blackBaseScore = 0;
    int whiteMobilityScore = 0;
    int blackMobilityScore = 0;
    int whitePawnScore = 0;
    int blackPawnScore = 0;

    while (board.WKnight) {
        int square = pop_LSB(board.WKnight);
        whiteBaseScore += Lookup::whiteKnightValue(square);
        int moves = countSetBits(M42::knight_attacks(square) & ~board.White);
        whiteMobilityScore += moves * 5;
    }
    while (board.WBishop) {
        int square = pop_LSB(board.WBishop);
        whiteBaseScore += Lookup::whiteBishopValue(square);
        int moves = countSetBits(M42::bishop_attacks(square, board.Occupied) & ~board.White);
        whiteMobilityScore += moves * 5;
    }
    while (board.WRook) {
        int square = pop_LSB(board.WRook);
        whiteBaseScore += Lookup::whiteRookValue(square);
        int moves = countSetBits(M42::rook_attacks(square, board.Occupied) & ~board.White);
        whiteMobilityScore += moves * 4;
        bool isOnOpenFile = (board.WPawn & FILES[square % 8]) == 0;
        if (isOnOpenFile) whiteMobilityScore += 10;
    }
    while (board.WQueen) {
        int square = pop_LSB(board.WQueen);
        whiteBaseScore += Lookup::whiteQueenValue(square);
        // int moves = countSetBits(M42::queen_attacks(square, board.Occupied));
        // whiteMobilityScore += moves * 5;
    }

    while (board.BKnight) {
        int square = pop_LSB(board.BKnight);
        blackBaseScore += Lookup::blackKnightValue(square);
        int moves = countSetBits(M42::knight_attacks(square) & ~board.Black);
        blackMobilityScore += moves * 5;
    }
    while (board.BBishop) {
        int square = pop_LSB(board.BBishop);
        blackBaseScore += Lookup::blackBishopValue(square);
        int moves = countSetBits(M42::bishop_attacks(square, board.Occupied) & ~board.Black);
        blackMobilityScore += moves * 5;
    }
    while (board.BRook) {
        int square = pop_LSB(board.BRook);
        blackBaseScore += Lookup::blackRookValue(square);
        int moves = countSetBits(M42::rook_attacks(square, board.Occupied) & ~board.Black);
        blackMobilityScore += moves * 4;
        bool isOnOpenFile = (board.BPawn & FILES[square % 8]) == 0;
        if (isOnOpenFile) blackMobilityScore += 10;
    }
    while (board.BQueen) {
        int square = pop_LSB(board.BQueen);
        blackBaseScore += Lookup::blackQueenValue(square);
        // int moves = countSetBits(M42::queen_attacks(square, board.Occupied));
        // blackMobilityScore += moves * 5;
    }

    u64 wP = board.WPawn;
    u64 bP = board.BPawn;
    u64 pawns = wP | bP;

    while (board.WPawn) {
        int square = pop_LSB(board.WPawn);
        whiteBaseScore += Lookup::whitePawnValue(square, blackBaseScore + whiteBaseScore);
        // Pawn structure
        bool isPassed = Lookup::isPassedPawn<true>(square, bP);
        bool isIsolated = Lookup::isIsolatedPawn(square, wP);
        bool isDoubled = Lookup::isDoubledPawn<true>(square, wP);
        if (isPassed) whitePawnScore += (blackBaseScore + whiteBaseScore < 3500) ? 90 : 50;
        if (isIsolated) whitePawnScore -= 20;
        if (isDoubled) whitePawnScore -= 20;
    }
    while (board.BPawn) {
        int square = pop_LSB(board.BPawn);
        blackBaseScore += Lookup::blackPawnValue(square, blackBaseScore + whiteBaseScore);
        // Pawn structure
        bool isPassed = Lookup::isPassedPawn<false>(square, wP);
        bool isIsolated = Lookup::isIsolatedPawn(square, bP);
        bool isDoubled = Lookup::isDoubledPawn<false>(square, bP);
        if (isPassed) blackPawnScore += (blackBaseScore + whiteBaseScore < 3500) ? 90 : 50;
        if (isIsolated) blackPawnScore -= 20;
        if (isDoubled) blackPawnScore -= 20;
    }

    int whiteKingSquare = get_LSB(board.WKing);
    whiteBaseScore += Lookup::whiteKingValue(whiteKingSquare, blackBaseScore + whiteBaseScore);
    int blackKingSquare = get_LSB(board.BKing);
    blackBaseScore += Lookup::blackKingValue(blackKingSquare, blackBaseScore + whiteBaseScore);

    return
        (whiteBaseScore + whitePawnScore + whiteMobilityScore) -
        (blackBaseScore + blackPawnScore + blackMobilityScore);
}

// Gets the best moves by checking the transposition table
vector<u32> reconstructMoves(Game game) {
    vector<u32> moves;
    bool finished = false;
    while (!finished) {
        auto transpositionEntry = Transposition::table.getEntry(game.zobristHash);
        if (transpositionEntry == nullptr) {
            cout << "Entry not found in transposition table." << endl;
            break;
        }
        if (transpositionEntry->bestMove == NO_MOVE || transpositionEntry->depth == 0) {
            finished = true;
        } else {
            moves.push_back(transpositionEntry->bestMove);
            game.makeMove(transpositionEntry->bestMove);
        }
    }
    return moves;
}

bool insufficientMaterial(const Board &board) {
    if (board.WPawn || board.BPawn) return false;
    if (board.WRook || board.BRook) return false;
    if (board.BQueen || board.WQueen) return false;
    if (board.WKnight && board.WBishop) return false;
    if (board.BKnight && board.BBishop) return false;
    if (countSetBits(board.WBishop) > 1 || countSetBits(board.BBishop) > 1) return false; // TODO: check if they are different color? very weird case -> requires promoting to bishop

    // 2 knights vs king + minor piece
    if (countSetBits(board.WKnight) > 1 && (board.BBishop || board.BKnight)) return false;
    if (countSetBits(board.BKnight) > 1 && (board.WBishop || board.WKnight)) return false;

    // 2+ knights
    if (countSetBits(board.WKnight) > 2 || countSetBits(board.BKnight) > 2) return false;

    return true; 
}
