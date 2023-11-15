#pragma once
#include <iostream>
#include "board.cpp"
#include "movegen.cpp"
#include "piecetables.cpp"
using namespace std;

const int INF = 1000000000;
const int WHITE_WIN = 100000000;
const int BLACK_WIN = -100000000;
const int DRAW = 0;
const int WHITE_CHECKMATE_THRESHOLD = 10000000;
const int BLACK_CHECKMATE_THRESHOLD = -10000000;

struct Evaluation {
    int score;
    vector<u32> bestMoves;

    Evaluation(int score, vector<u32> bestMoves) : score(score), bestMoves(bestMoves) {}
};

void onlyMovesTo(vector<u32> &moves, const u16 &to) {
    for (int i = moves.size() - 1; i >= 0; i--) {
        if (Move::to(moves[i]) != to) {
            moves.erase(moves.begin() + i);
        }
    }
}

void orderMoves(vector<u32> &moves) {
    vector<u32> promotions;
    vector<u32> highValueCaptures;
    vector<u32> pawnCaptures;
    vector<u32> otherCaptures;
    vector<u32> otherMoves;
    vector<u32> kingMoves;
    for (u32 move : moves) {
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        u16 pieceMoved = Move::pieceMoved(move);
        u16 pieceCaptured = Move::pieceCaptured(move);
        if (Move::promotedTo(move) != NO_PIECE) {
            promotions.push_back(move);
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
    moves.insert(moves.end(), promotions.begin(), promotions.end());
    moves.insert(moves.end(), highValueCaptures.begin(), highValueCaptures.end());
    moves.insert(moves.end(), pawnCaptures.begin(), pawnCaptures.end());
    moves.insert(moves.end(), otherCaptures.begin(), otherCaptures.end());
    moves.insert(moves.end(), otherMoves.begin(), otherMoves.end());
    moves.insert(moves.end(), kingMoves.begin(), kingMoves.end());
}

void orderMovesOnlyAttacks(vector<u32> &moves) {
    vector<u32> highValueCaptures;
    vector<u32> pawnCaptures;
    vector<u32> otherCaptures;
    for (u32 move : moves) {
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        u16 pieceMoved = Move::pieceMoved(move);
        u16 pieceCaptured = Move::pieceCaptured(move);
        if (pieceCaptured != NO_PIECE) {
            if (basePieceValue[pieceCaptured] - basePieceValue[pieceMoved] > 0) {
                highValueCaptures.push_back(move);
            } else if (pieceMoved == PAWN && pieceCaptured == PAWN) {
                pawnCaptures.push_back(move);
            } else {
                otherCaptures.push_back(move);
            }
        }
    }
    moves.clear();
    moves.insert(moves.end(), highValueCaptures.begin(), highValueCaptures.end());
    moves.insert(moves.end(), pawnCaptures.begin(), pawnCaptures.end());
    moves.insert(moves.end(), otherCaptures.begin(), otherCaptures.end());
}

int staticEvaluation(Game::Game game, int moveSize = 0) {
    int whiteScore = 0;
    int blackScore = 0;

    while (game.board.WPawn) {
        int square = pop_LSB(game.board.WPawn);
        whiteScore += Lookup::whitePawnValue(square);
    }
    while (game.board.WKnight) {
        int square = pop_LSB(game.board.WKnight);
        whiteScore += Lookup::whiteKnightValue(square);
    }
    while (game.board.WBishop) {
        int square = pop_LSB(game.board.WBishop);
        whiteScore += Lookup::whiteBishopValue(square);
    }
    while (game.board.WRook) {
        int square = pop_LSB(game.board.WRook);
        whiteScore += Lookup::whiteRookValue(square);
    }
    while (game.board.WQueen) {
        int square = pop_LSB(game.board.WQueen);
        whiteScore += Lookup::whiteQueenValue(square);
    }

    while (game.board.BPawn) {
        int square = pop_LSB(game.board.BPawn);
        blackScore += Lookup::blackPawnValue(square);
    }
    while (game.board.BKnight) {
        int square = pop_LSB(game.board.BKnight);
        blackScore += Lookup::blackKnightValue(square);
    }
    while (game.board.BBishop) {
        int square = pop_LSB(game.board.BBishop);
        blackScore += Lookup::blackBishopValue(square);
    }
    while (game.board.BRook) {
        int square = pop_LSB(game.board.BRook);
        blackScore += Lookup::blackRookValue(square);
    }
    while (game.board.BQueen) {
        int square = pop_LSB(game.board.BQueen);
        blackScore += Lookup::blackQueenValue(square);
    }

    int whiteKingSquare = get_LSB(game.board.WKing);
    whiteScore += Lookup::whiteKingValue(whiteKingSquare, (blackScore + whiteScore) <= 3000);
    int blackKingSquare = get_LSB(game.board.BKing);
    blackScore += Lookup::blackKingValue(blackKingSquare, (blackScore + whiteScore) <= 3000);

    return whiteScore - blackScore;
}

int searchEvalOnlyCaptures(const Game::Game &game, int alpha = -INF, int beta = INF, u16 lastSquare = NO_SQUARE) {
    auto moves = getCaptures(game);
    if (lastSquare != NO_SQUARE) {
        onlyMovesTo(moves, lastSquare);
    }
    if (moves.size() == 0) {
        if (isInCheck(game)) {
            return game.whiteToMove ? BLACK_WIN : WHITE_WIN;
        } else {
            return staticEvaluation(game);
        }
    }

    orderMovesOnlyAttacks(moves);
    vector<Game::Game> nextGames;
    for (u32 move : moves) {
        nextGames.push_back(Move::apply(game, move));
    }
    if (game.whiteToMove) {
        int maxEval = staticEvaluation(game); // give possibility to not do stupid captures
        for (int i; i < nextGames.size(); i++) {
            int eval = searchEvalOnlyCaptures(nextGames[i], alpha, beta, Move::to(moves[i]));
            if (eval > maxEval) {
                if (eval > WHITE_CHECKMATE_THRESHOLD) {
                    eval -= 1;
                }
                else if (eval < BLACK_CHECKMATE_THRESHOLD) {
                    eval += 1;
                }
                alpha = max(alpha, eval);
                maxEval = eval;
                if (alpha >= beta) {
                    break;
                }
            }
        }
        return maxEval;
    } else {
        int minEval = staticEvaluation(game);
        for (int i; i < nextGames.size(); i++) {
            int eval = searchEvalOnlyCaptures(nextGames[i], alpha, beta, Move::to(moves[i]));
            if (eval < minEval) {
                if (eval > WHITE_CHECKMATE_THRESHOLD) {
                    eval -= 1;
                }
                else if (eval < BLACK_CHECKMATE_THRESHOLD) {
                    eval += 1;
                }
                beta = min(beta, eval);
                minEval = eval;
                if (alpha >= beta) {
                    break;
                }
            }
        }
        return minEval;
    }
}

Evaluation searchEval(const Game::Game &game, int depth, int currentDepth = 1, int alpha = -INF, int beta = INF, u16 lastSquare = -1) {
    if (depth == 0) {
        int staticEv = staticEvaluation(game);
        // return Evaluation(staticEv, {});
        int capturesEv = searchEvalOnlyCaptures(game, max(staticEv, alpha), beta);
        if (game.whiteToMove) {
            return (staticEv >= capturesEv) ? Evaluation(staticEv, {}) : Evaluation(capturesEv, {});
        } else {
            return (staticEv <= capturesEv) ? Evaluation(staticEv, {}) : Evaluation(capturesEv, {});
        }
    }
    auto moves = getMoves(game);
    if (moves.size() == 0) {
        if (isInCheck(game)) {
            return Evaluation(game.whiteToMove ? BLACK_WIN : WHITE_WIN, {});
        } else {
            return Evaluation(0, {});
        }
    }

    orderMoves(moves);
    vector<Game::Game> nextGames;
    for (u32 move : moves) {
        nextGames.push_back(Move::apply(game, move));
    }
    if (game.whiteToMove) {
        Evaluation maxEval = Evaluation(-INF, {});
        for (int i; i < nextGames.size(); i++) {
            Evaluation eval = searchEval(nextGames[i], depth - 1, currentDepth + 1, alpha, beta, Move::to(moves[i]));
            if (eval.score > maxEval.score) {
                if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
                    eval.score -= 1;
                }
                else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
                    eval.score += 1;
                }
                alpha = max(alpha, eval.score);
                maxEval = eval;
                maxEval.bestMoves.push_back(moves[i]);
                if (alpha >= beta) {
                    break;
                }
            }
        }
        return maxEval;
    } else {
        Evaluation minEval = Evaluation(INF, {});
        for (int i; i < nextGames.size(); i++) {
            Evaluation eval = searchEval(nextGames[i], depth - 1, currentDepth + 1, alpha, beta, Move::to(moves[i]));
            if (eval.score < minEval.score) {
                if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
                    eval.score -= 1;
                }
                else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
                    eval.score += 1;
                }
                beta = min(beta, eval.score);
                minEval = eval;
                minEval.bestMoves.push_back(moves[i]);
                if (alpha >= beta) {
                    break;
                }
            }
        }
        return minEval;
    }
}

bool isFinished(const Game::Game &g) {
    auto moves = getMoves(g);
    return moves.size() == 0;
}

int getResult(const Game::Game &g) {
    auto moves = getMoves(g);
    assert(moves.size() == 0);
    if (isInCheck(g)) {
        return g.whiteToMove ? BLACK_WIN : WHITE_WIN;
    } else {
        return DRAW;
    }
}
