#pragma once
#include <thread>
#include <condition_variable>
#include "zobrist/transpositiontable.cpp"
#include "board.cpp"
#include "movegen.cpp"
#include "piecetables.cpp"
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

void orderMovesOnlyCaptures(vector<u32> &moves, u32 bestMove = NO_MOVE) {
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
    int whiteScore = 0;
    int blackScore = 0;

    while (board.WPawn) {
        int square = pop_LSB(board.WPawn);
        whiteScore += Lookup::whitePawnValue(square);
    }
    while (board.WKnight) {
        int square = pop_LSB(board.WKnight);
        whiteScore += Lookup::whiteKnightValue(square);
    }
    while (board.WBishop) {
        int square = pop_LSB(board.WBishop);
        whiteScore += Lookup::whiteBishopValue(square);
    }
    while (board.WRook) {
        int square = pop_LSB(board.WRook);
        whiteScore += Lookup::whiteRookValue(square);
    }
    while (board.WQueen) {
        int square = pop_LSB(board.WQueen);
        whiteScore += Lookup::whiteQueenValue(square);
    }

    while (board.BPawn) {
        int square = pop_LSB(board.BPawn);
        blackScore += Lookup::blackPawnValue(square);
    }
    while (board.BKnight) {
        int square = pop_LSB(board.BKnight);
        blackScore += Lookup::blackKnightValue(square);
    }
    while (board.BBishop) {
        int square = pop_LSB(board.BBishop);
        blackScore += Lookup::blackBishopValue(square);
    }
    while (board.BRook) {
        int square = pop_LSB(board.BRook);
        blackScore += Lookup::blackRookValue(square);
    }
    while (board.BQueen) {
        int square = pop_LSB(board.BQueen);
        blackScore += Lookup::blackQueenValue(square);
    }

    int whiteKingSquare = get_LSB(board.WKing);
    whiteScore += Lookup::whiteKingValue(whiteKingSquare, (blackScore + whiteScore) <= 3000);
    int blackKingSquare = get_LSB(board.BKing);
    blackScore += Lookup::blackKingValue(blackKingSquare, (blackScore + whiteScore) <= 3000);

    return whiteScore - blackScore;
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
