#pragma once
#include <iostream>
#include "board.cpp"
#include "movegen.cpp"
using namespace std;

const int INF = 1000000000;
const int WHITE_WIN = 100000000;
const int BLACK_WIN = -100000000;
const int WHITE_CHECKMATE_THRESHOLD = 10000000;
const int BLACK_CHECKMATE_THRESHOLD = -10000000;

const int basePieceValue[7] = {0, PAWN_VALUE, KNIGHT_VALUE, BISHOP_VALUE, ROOK_VALUE, QUEEN_VALUE, 0};

struct Evaluation {
    int score;
    vector<Move> bestMoves;

    constexpr Evaluation(int score, vector<Move> bestMoves) : score(score), bestMoves(bestMoves) {}
};

void printEval(const Evaluation &eval) {
    string evalString;
    if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
        evalString = "M" + to_string((WHITE_WIN - eval.score)/2 + 1);
    }
    else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
        evalString = "-M" + to_string((WHITE_WIN + eval.score)/2 + 1);
    }
    else {
        evalString = to_string(eval.score);
    }
    cout << "Eval: [" << evalString << "] ";
    cout << "Best moves: ";
    for (int i = eval.bestMoves.size() - 1; i >= 0; i--) {
        cout << toAlgebraic(eval.bestMoves[i].from) << "->" << toAlgebraic(eval.bestMoves[i].to) << " ";
    }
    cout << endl;
}

void orderMoves(vector<Move> &moves) {
    vector<Move> promotions;
    vector<Move> highValueCaptures;
    vector<Move> pawnCaptures;
    vector<Move> otherCaptures;
    vector<Move> otherMoves;
    vector<Move> kingMoves;
    for (Move move : moves) {
        if (move.promotedTo != NO_PIECE) {
            promotions.push_back(move);
        }
        if (move.pieceCaptured != NO_PIECE) {
            if (basePieceValue[move.pieceCaptured] - basePieceValue[move.pieceMoved] > 0) {
                highValueCaptures.push_back(move);
            } else if (move.pieceMoved == PAWN && move.pieceCaptured == PAWN) {
                pawnCaptures.push_back(move);
            } else {
                otherCaptures.push_back(move);
            }
        } else {
            if (move.pieceMoved == KING) kingMoves.push_back(move);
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

int staticEvaluation(const Game &game, int moveSize = 0) {
    int score = 0;
    for (int i = 0; i < 64; i++) {
        int piece = getPieceAt(game, i);
        if (piece == NO_PIECE) continue;
        int pieceValue = basePieceValue[abs(piece)];
        if (piece > 0) {
            // TODO piece square table
            score += pieceValue;
        } else {
            score -= pieceValue;
        }
    }
    // small move sizes penalize the position TODO not penalize castling
    if (game.whiteToMove) score -= moveSize;
    if (game.whiteToMove) score += moveSize;
    return score;
}

int evaluateOnlyCaptures(const Game &game, int alpha = -INF, int beta = INF, int lastSquare = -1) {
    auto moves = getCaptures(game);
    if (moves.size() == 0) {
        if (isInCheck(game)) {
            return Evaluation(game.whiteToMove ? BLACK_WIN : WHITE_WIN, {});
        } else {
            return Evaluation(0, {});
        }
    }
    if (depth <= 0) {
        int moveSize = moves.size();
        onlyCaptures(moves, lastSquare);
        if (moves.size() == 0) {
            return Evaluation(staticEvaluation(game, moveSize), {});
        }
    }

    orderMoves(moves);
    vector<Game> nextGames;
    for (Move move : moves) {
        nextGames.push_back(applyMove(game, move));
    }
    if (game.whiteToMove) {
        Evaluation maxEval = Evaluation(-INF, {});
        for (int i; i < nextGames.size(); i++) {
            Evaluation eval = evaluate(nextGames[i], depth - 1, currentDepth + 1, alpha, beta, moves[i].to);
            if (eval.score > maxEval.score) {
                if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
                    eval.score = WHITE_WIN - eval.bestMoves.size();
                }
                else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
                    eval.score = BLACK_WIN + eval.bestMoves.size();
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
            Evaluation eval = evaluate(nextGames[i], depth - 1, currentDepth + 1, alpha, beta, moves[i].to);
            if (eval.score < minEval.score) {
                if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
                    eval.score = WHITE_WIN - eval.bestMoves.size();
                }
                else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
                    eval.score = BLACK_WIN + eval.bestMoves.size();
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

Evaluation evaluate(const Game &game, int depth, int currentDepth = 1, int alpha = -INF, int beta = INF, int lastSquare = -1) {
    auto moves = getMoves(game);
    if (moves.size() == 0) {
        if (isInCheck(game)) {
            return Evaluation(game.whiteToMove ? BLACK_WIN : WHITE_WIN, {});
        } else {
            return Evaluation(0, {});
        }
    }
    if (depth == 0) {
        int moveSize = moves.size();
        onlyCaptures(moves, lastSquare);
        if (moves.size() == 0) {
            return Evaluation(staticEvaluation(game, moveSize), {});
        }
    }

    orderMoves(moves);
    vector<Game> nextGames;
    for (Move move : moves) {
        nextGames.push_back(applyMove(game, move));
    }
    if (game.whiteToMove) {
        Evaluation maxEval = Evaluation(-INF, {});
        for (int i; i < nextGames.size(); i++) {
            Evaluation eval = evaluate(nextGames[i], depth - 1, currentDepth + 1, alpha, beta, moves[i].to);
            if (eval.score > maxEval.score) {
                if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
                    eval.score = WHITE_WIN - eval.bestMoves.size();
                }
                else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
                    eval.score = BLACK_WIN + eval.bestMoves.size();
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
            Evaluation eval = evaluate(nextGames[i], depth - 1, currentDepth + 1, alpha, beta, moves[i].to);
            if (eval.score < minEval.score) {
                if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
                    eval.score = WHITE_WIN - eval.bestMoves.size();
                }
                else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
                    eval.score = BLACK_WIN + eval.bestMoves.size();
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