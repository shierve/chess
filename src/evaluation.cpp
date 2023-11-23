#pragma once
#include <thread>
#include <condition_variable>
#include <vector>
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

void orderMoves(vector<u32> &moves, const u16 &lastSquare, const u32 &bestMove = NO_MOVE) {
    vector<u32> promotions;
    vector<u32> capturesToSquare;
    vector<u32> goodCaptures;
    vector<u32> equalCaptures;
    vector<u32> otherMoves;
    vector<u32> badCaptures;
    vector<u32> kingMoves;
    bool bestMoveFound = false;
    for (u32 move : moves) {
        if (move == bestMove) {
            bestMoveFound = true;
            continue;
        }
        // u16 from = Move::from(move);
        // u16 to = Move::to(move);
        u16 pieceMoved = Move::pieceMoved(move);
        u16 pieceCaptured = Move::pieceCaptured(move);
        if (Move::promotedTo(move) != NO_PIECE) {
            promotions.push_back(move);
            continue;
        }
        if (pieceCaptured != NO_PIECE) {
            if (basePieceValue[pieceCaptured] - basePieceValue[pieceMoved] > 0) {
                if (Move::to(move) == lastSquare) {
                    capturesToSquare.push_back(move);
                } else {
                    auto it = goodCaptures.begin();
                    while (it != goodCaptures.end() && basePieceValue[Move::pieceCaptured(*it)] - basePieceValue[Move::pieceMoved(*it)] > basePieceValue[pieceCaptured] - basePieceValue[pieceMoved]) {
                        it++;
                    }
                    goodCaptures.insert(it, move);
                }
            } else if (basePieceValue[pieceCaptured] - basePieceValue[pieceMoved] == 0) {
                if (Move::to(move) == lastSquare) {
                    capturesToSquare.push_back(move);
                } else {
                    equalCaptures.push_back(move);
                }
            } else {
                badCaptures.push_back(move);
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
    moves.insert(moves.end(), capturesToSquare.begin(), capturesToSquare.end());
    moves.insert(moves.end(), goodCaptures.begin(), goodCaptures.end());
    moves.insert(moves.end(), equalCaptures.begin(), equalCaptures.end());
    moves.insert(moves.end(), badCaptures.begin(), badCaptures.end());
    moves.insert(moves.end(), otherMoves.begin(), otherMoves.end());
    moves.insert(moves.end(), kingMoves.begin(), kingMoves.end());
}

void orderCaptures(vector<u32> &moves, const u16 &lastSquare, const u32 &bestMove = NO_MOVE) {
    vector<u32> capturesToSquare;
    vector<u32> goodCaptures;
    vector<u32> equalCaptures;
    vector<u32> badCaptures;

    bool bestMoveFound = false;
    for (u32 move : moves) {
        if (move == bestMove) {
            bestMoveFound = true;
            continue;
        }
        u16 pieceMoved = Move::pieceMoved(move);
        u16 pieceCaptured = Move::pieceCaptured(move);
        if (basePieceValue[pieceCaptured] - basePieceValue[pieceMoved] > 0) {
            if (Move::to(move) == lastSquare) {
                capturesToSquare.push_back(move);
            } else {
                auto it = goodCaptures.begin();
                while (it != goodCaptures.end() && basePieceValue[Move::pieceCaptured(*it)] - basePieceValue[Move::pieceMoved(*it)] > basePieceValue[pieceCaptured] - basePieceValue[pieceMoved]) {
                    it++;
                }
                goodCaptures.insert(it, move);
            }
        } else if (basePieceValue[pieceCaptured] - basePieceValue[pieceMoved] == 0) {
            if (Move::to(move) == lastSquare) {
                capturesToSquare.push_back(move);
            } else {
                equalCaptures.push_back(move);
            }
        } else {
            badCaptures.push_back(move);
        }
    }
    moves.clear();
    if (bestMoveFound) {
        moves.push_back(bestMove);
    }
    moves.insert(moves.end(), capturesToSquare.begin(), capturesToSquare.end());
    moves.insert(moves.end(), goodCaptures.begin(), goodCaptures.end());
    moves.insert(moves.end(), equalCaptures.begin(), equalCaptures.end());
    moves.insert(moves.end(), badCaptures.begin(), badCaptures.end());
}

const int pawnPhase = 0;
const int knightPhase = 1;
const int bishopPhase = 1;
const int rookPhase = 2;
const int queenPhase = 4;
const int totalPhase = pawnPhase * 16 + knightPhase * 4 + bishopPhase * 4 + rookPhase * 4 + queenPhase * 2;

int staticEvaluation(Board board, int moveSize = 0) {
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
        whiteMobilityScore += moves * 5;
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
        blackMobilityScore += moves * 5;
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

    int wOpeningScore = 0;
    int wEndgameScore = 0;
    int bOpeningScore = 0;
    int bEndgameScore = 0;
    while (board.WPawn) {
        int square = pop_LSB(board.WPawn);
        wOpeningScore += Lookup::whitePawnValue<false>(square);
        wEndgameScore += Lookup::whitePawnValue<true>(square);
        // Pawn structure
        bool isPassed = Lookup::isPassedPawn<true>(square, bP);
        bool isIsolated = Lookup::isIsolatedPawn(square, wP);
        bool isDoubled = Lookup::isDoubledPawn<true>(square, wP);
        if (isPassed) {
            wOpeningScore += 35;
            wEndgameScore += 60;
        }
        if (isIsolated) whitePawnScore -= 20;
        if (isDoubled) whitePawnScore -= 20;
    }
    while (board.BPawn) {
        int square = pop_LSB(board.BPawn);
        bOpeningScore += Lookup::blackPawnValue<false>(square);
        bEndgameScore += Lookup::blackPawnValue<true>(square);
        // Pawn structure
        bool isPassed = Lookup::isPassedPawn<false>(square, wP);
        bool isIsolated = Lookup::isIsolatedPawn(square, bP);
        bool isDoubled = Lookup::isDoubledPawn<false>(square, bP);
        if (isPassed) {
            bOpeningScore += 35;
            bEndgameScore += 60;
        }
        if (isIsolated) blackPawnScore -= 20;
        if (isDoubled) blackPawnScore -= 20;
    }

    int whiteKingSquare = get_LSB(board.WKing);
    wOpeningScore += Lookup::whiteKingValue<false>(whiteKingSquare);
    wEndgameScore += Lookup::whiteKingValue<true>(whiteKingSquare);
    int blackKingSquare = get_LSB(board.BKing);
    bOpeningScore += Lookup::blackKingValue<false>(blackKingSquare);
    bEndgameScore += Lookup::blackKingValue<true>(blackKingSquare);

    int whiteScore = ((wOpeningScore * (256 - phase)) + (wEndgameScore * phase)) / 256;
    int blackScore = ((bOpeningScore * (256 - phase)) + (bEndgameScore * phase)) / 256;

    return
        (whiteBaseScore + whitePawnScore + whiteMobilityScore + whiteScore) -
        (blackBaseScore + blackPawnScore + blackMobilityScore + blackScore);
}

// Gets the best moves by checking the transposition table
vector<u32> reconstructMoves(Game game) {
    vector<u32> moves;
    bool finished = false;
    vector<u64> visited;
    while (true) {
        visited.push_back(game.zobristHash);
        auto transpositionEntry = Transposition::table.getEntry(game.zobristHash);
        if (transpositionEntry == nullptr) {
            cout << "Entry not found in transposition table." << endl;
            break;
        }
        if (transpositionEntry->bestMove == NO_MOVE || transpositionEntry->depth <= 0) {
            break;
        } else {
            moves.push_back(transpositionEntry->bestMove);
            game.makeMove(transpositionEntry->bestMove);
            // detect loop
            if (find(visited.begin(), visited.end(), game.zobristHash) != visited.end()) {
                break;
            }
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
