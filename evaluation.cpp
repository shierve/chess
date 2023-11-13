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

int staticEvaluation(const Game &game) {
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
    return score;
}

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

Evaluation evaluate(const Game &game, int depth, int alpha = -INF, int beta = INF) {
    if (depth == 0) {
        return Evaluation(staticEvaluation(game), {});
    }
    auto moves = getMoves(game);
    if (moves.size() == 0) {
        if (isInCheck(game)) {
            return Evaluation(game.whiteToMove ? BLACK_WIN : WHITE_WIN, {});
        } else {
            return Evaluation(0, {});
        }
    }

    vector<Game> nextGames;
    for (Move move : moves) {
        nextGames.push_back(applyMove(game, move));
    }
    if (game.whiteToMove) {
        Evaluation maxEval = Evaluation(-INF, {});
        // TODO move ordering
        for (int i; i < nextGames.size(); i++) {
            Evaluation eval = evaluate(nextGames[i], depth - 1, alpha, beta);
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
        // TODO move ordering
        for (int i; i < nextGames.size(); i++) {
            Evaluation eval = evaluate(nextGames[i], depth - 1, alpha, beta);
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