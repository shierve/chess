#pragma once
#include <chrono>
#include "evaluation.cpp"
#include "print.cpp"

struct SearchResult {
    Evaluation eval;
    int depth;

    SearchResult(Evaluation eval, int depth) : eval(eval), depth(depth) {}
};

const int SEARCH_DEPTH_LIMIT = 64;
const int QUIESCENCE_DEPTH_LIMIT = -8;

namespace Search {
    chrono::high_resolution_clock::time_point startTime;
    int timer_ms = 0;
    int bestRootEval = NO_EVAL;
    u32 bestRootMove = NO_MOVE;

    bool timeOver() {
        if (timer_ms == 0) {
            return false;
        }
        auto currentTime = chrono::high_resolution_clock::now();
        auto elapsedTime = chrono::duration_cast<chrono::milliseconds>(currentTime - startTime).count();
        return elapsedTime >= timer_ms;
    }

    bool isThreefoldRepetition(const Game &g) {
        if (g.history.size() >= 2) {
            int repetitions = 0;
            int size = g.history.size();
            for (int i = 2; i <= g.halfMoveClock; i+=2) {
                if (g.history[size - i] == g.zobristHash) {
                    repetitions++;
                }
            }
            if (repetitions >= 2) {
                return true;
            }
        }
        return false;
    }

    int quiescenceSearch(Game &game, int depth = 0, int alpha = -INF, int beta = INF, u16 lastSquare = NO_SQUARE) {
        if (timeOver()) {
            return NO_EVAL;
        }
        if (insufficientMaterial(game.board)) {
            return DRAW;
        }
        if (depth < QUIESCENCE_DEPTH_LIMIT) {
            return staticEvaluation(game.board);
        }
        auto transpositionEntry = Transposition::table.getEntry(game.zobristHash);
        u32 bestMove = NO_MOVE;
        if (transpositionEntry != nullptr) {
            if (transpositionEntry->depth >= depth) {
                return transpositionEntry->score;
            }
            bestMove = transpositionEntry->bestMove;
        }

        bool isCheck = isInCheck(game);

        auto moves = isCheck ? Movegen::getMoves(game) : Movegen::getCaptures(game); // evasions if in check
        if (lastSquare != NO_SQUARE) {
            onlyMovesTo(moves, lastSquare);
        }
        if (moves.size() == 0) {
            if (isCheck) {
                // auto allMoves = Movegen::getMoves(game);
                int eval = game.whiteToMove ? BLACK_WIN : WHITE_WIN;
                Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE);
                return eval;
            } else {
                int eval = staticEvaluation(game.board);
                Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE);
                return eval;
            }
        }

        if (isCheck) {
            orderMoves(moves, bestMove);
        } else {
            orderCaptures(moves, bestMove);
        }

        if (game.whiteToMove) {
            int maxEval = -INF;
            if (!isCheck) { // No stand pat if in check
                maxEval = staticEvaluation(game.board);
                alpha = max(alpha, maxEval);
                if (alpha >= beta) {
                    return maxEval;
                }
            }
            u32 bestMove = NO_MOVE;
            for (int i; i < moves.size(); i++) {
                auto unmakeInfo = game.makeMove(moves[i]);
                int eval = quiescenceSearch(game, depth - 1, alpha, beta, lastSquare);
                if (eval > maxEval && eval != NO_EVAL) {
                    if (eval > WHITE_CHECKMATE_THRESHOLD) {
                        eval -= 1;
                    }
                    else if (eval < BLACK_CHECKMATE_THRESHOLD) {
                        eval += 1;
                    }
                    alpha = max(alpha, eval);
                    maxEval = eval;
                    bestMove = moves[i];
                    if (alpha >= beta) {
                        game.unmakeMove(moves[i], unmakeInfo);
                        break;
                    }
                }
                game.unmakeMove(moves[i], unmakeInfo);
            }
            if (bestMove != NO_MOVE) {
                Transposition::table.updateEntry(game.zobristHash, maxEval, depth, bestMove);
            }
            return maxEval;
        } else {
            int minEval = INF;
            if (!isCheck) { // No stand pat if in check
                minEval = staticEvaluation(game.board);
                beta = min(beta, minEval);
                if (alpha >= beta) {
                    return minEval;
                }
            }
            int bestMove = NO_MOVE;
            for (int i; i < moves.size(); i++) {
                auto unmakeInfo = game.makeMove(moves[i]);
                int eval = quiescenceSearch(game, depth - 1, alpha, beta, lastSquare);
                if (eval < minEval && eval != NO_EVAL) {
                    if (eval > WHITE_CHECKMATE_THRESHOLD) {
                        eval -= 1;
                    }
                    else if (eval < BLACK_CHECKMATE_THRESHOLD) {
                        eval += 1;
                    }
                    beta = min(beta, eval);
                    minEval = eval;
                    bestMove = moves[i];
                    if (alpha >= beta) {
                        game.unmakeMove(moves[i], unmakeInfo);
                        break;
                    }
                }
                game.unmakeMove(moves[i], unmakeInfo);
            }
            if (bestMove != NO_MOVE) {
                Transposition::table.updateEntry(game.zobristHash, minEval, depth, bestMove);
            }
            return minEval;
        }
    }

    template<bool IsRoot>
    Evaluation searchEval(Game &game, int depth, int alpha = -INF, int beta = INF, u16 lastSquare = NO_SQUARE) {
        if (timeOver()) {
            return Evaluation(NO_EVAL, NO_MOVE);
        }
        if (insufficientMaterial(game.board)) {
            return Evaluation(DRAW, NO_MOVE);
        }
        if (isThreefoldRepetition(game)) {
            return Evaluation(DRAW, NO_MOVE);
        }
        auto transpositionEntry = Transposition::table.getEntry(game.zobristHash);
        u32 bestMove = NO_MOVE;
        if (transpositionEntry != nullptr) {
            if (transpositionEntry->depth >= depth) {
                return Evaluation(transpositionEntry->score, transpositionEntry->bestMove);
            }
            bestMove = transpositionEntry->bestMove;
        }

        if (depth == 0) {
            int staticEv = staticEvaluation(game.board);
            int capturesEv = quiescenceSearch(game, 0, max(staticEv, alpha), min(staticEv, beta), lastSquare);
            if (game.whiteToMove) {
                auto eval = (staticEv >= capturesEv) ? Evaluation(staticEv, {}) : Evaluation(capturesEv, {});
                // Transposition::table.updateEntry(game.zobristHash, eval.score, 0, NO_MOVE);
                return eval;
            } else {
                auto eval = (staticEv <= capturesEv) ? Evaluation(staticEv, {}) : Evaluation(capturesEv, {});
                // Transposition::table.updateEntry(game.zobristHash, eval.score, 0, NO_MOVE);
                return eval;
            }
        }

        auto moves = Movegen::getMoves(game);
        if (moves.size() == 0) {
            if (isInCheck(game)) {
                auto eval = Evaluation(game.whiteToMove ? BLACK_WIN : WHITE_WIN, {});
                Transposition::table.updateEntry(game.zobristHash, eval.score, depth, NO_MOVE);
                return eval;
            } else {
                auto eval = Evaluation(0, {});
                Transposition::table.updateEntry(game.zobristHash, eval.score, depth, NO_MOVE);
                return eval;
            }
        }

        orderMoves(moves, bestMove);
        if (game.whiteToMove) {
            Evaluation maxEval = Evaluation(-INF, NO_MOVE);
            for (int i; i < moves.size(); i++) {
                auto unmakeInfo = game.makeMove(moves[i]);
                Evaluation eval = searchEval<false>(game, depth - 1, alpha, beta);
                if (eval.score > maxEval.score && eval.score != NO_EVAL) {
                    if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
                        eval.score -= 1;
                    }
                    else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
                        eval.score += 1;
                    }
                    alpha = max(alpha, eval.score);
                    maxEval = eval;
                    maxEval.bestMove = moves[i];
                    if constexpr (IsRoot) {
                        if (!timeOver()) {
                            bestRootEval = maxEval.score;
                            bestRootMove = maxEval.bestMove;
                        }
                    }
                    if (alpha >= beta) {
                        game.unmakeMove(moves[i], unmakeInfo);
                        break;
                    }
                }
                game.unmakeMove(moves[i], unmakeInfo);
            }
            if (maxEval.score != -INF) {
                Transposition::table.updateEntry(game.zobristHash, maxEval.score, depth, maxEval.bestMove);
            }
            return maxEval;
        } else {
            Evaluation minEval = Evaluation(INF, NO_MOVE);
            for (int i; i < moves.size(); i++) {
                auto unmakeInfo = game.makeMove(moves[i]);
                Evaluation eval = searchEval<false>(game, depth - 1, alpha, beta);
                if (eval.score < minEval.score && eval.score != NO_EVAL) {
                    if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
                        eval.score -= 1;
                    }
                    else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
                        eval.score += 1;
                    }
                    beta = min(beta, eval.score);
                    minEval = eval;
                    minEval.bestMove = moves[i];
                    if constexpr (IsRoot) {
                        if (!timeOver()) {
                            bestRootEval = minEval.score;
                            bestRootMove = minEval.bestMove;
                        }
                    }
                    if (alpha >= beta) {
                        game.unmakeMove(moves[i], unmakeInfo);
                        break;
                    }
                }
                game.unmakeMove(moves[i], unmakeInfo);
            }
            if (minEval.score != INF) {
                Transposition::table.updateEntry(game.zobristHash, minEval.score, depth, minEval.bestMove);
            }
            return minEval;
        }
    }

    Evaluation iterativeDeepening(Game &game, int depth) {
        Transposition::table.clear();
        Evaluation eval = Evaluation(0, NO_MOVE);
        for (int d = 1; d <= depth; d++) {
            // cout << d << endl;
            eval = searchEval<true>(game, d);
            if (eval.score > WHITE_CHECKMATE_THRESHOLD || eval.score < BLACK_CHECKMATE_THRESHOLD) {
                break;
            }
        }
        return eval;
    }

    // Search with aspiration windows (Not working ??)
    // SearchResult search2(Game &game, int time_ms) {
    //     startTime = chrono::high_resolution_clock::now();
    //     timer_ms = time_ms;
    //     bestRootEval = NO_EVAL;
    //     bestRootMove = NO_MOVE;

    //     bool timedOut = false;
    //     int depth = 1;
    //     int alpha = -INF;
    //     int beta = INF;
    //     while (true) {
    //         // Evaluation eval = searchEval<true>(game, depth, alpha, beta);
    //         Evaluation eval = searchEval<true>(game, depth);
    //         if (timeOver()) {
    //             timedOut = true;
    //             break;
    //         }
    //         // if (eval.score <= alpha || eval.score >= beta) {
    //         //     // cout << "Window fail at depth " << depth << endl;
    //         //     eval = searchEval<true>(game, depth); // search with open window
    //         // }
    //         if (eval.score > WHITE_CHECKMATE_THRESHOLD || eval.score < BLACK_CHECKMATE_THRESHOLD || depth >= SEARCH_DEPTH_LIMIT) {
    //             break;
    //         }
    //         alpha = eval.score - 50;
    //         beta = eval.score + 50;
    //         depth++;
    //     }

    //     Evaluation bestEval = Evaluation(bestRootEval, bestRootMove);

    //     int timer_ms = 0;
    //     bestRootEval = NO_EVAL;
    //     bestRootMove = NO_MOVE;

    //     return SearchResult(bestEval, depth);
    // }

    SearchResult search(Game &game, int time_ms) {
        startTime = chrono::high_resolution_clock::now();
        timer_ms = time_ms;
        bestRootEval = NO_EVAL;
        bestRootMove = NO_MOVE;

        bool timedOut = false;
        int depth = 1;
        while (true) {
            Evaluation eval = searchEval<true>(game, depth);
            if (timeOver()) {
                timedOut = true;
                break;
            }
            if (eval.score > WHITE_CHECKMATE_THRESHOLD || eval.score < BLACK_CHECKMATE_THRESHOLD || depth >= SEARCH_DEPTH_LIMIT) {
                bestRootEval = eval.score;
                bestRootMove = eval.bestMove;
                break;
            }
            depth++;
        }

        Evaluation bestEval = Evaluation(bestRootEval, bestRootMove);

        int timer_ms = 0;
        bestRootEval = NO_EVAL;
        bestRootMove = NO_MOVE;

        return SearchResult(bestEval, depth);
    }

    bool isFinished(const Game &g) {
        if (isThreefoldRepetition(g)) {
            return true;
        }
        auto moves = Movegen::getMoves(g);
        return moves.size() == 0;
    }

    int getResult(const Game &g) {
        if (isThreefoldRepetition(g)) {
            return DRAW;
        }
        auto moves = Movegen::getMoves(g);
        assert(moves.size() == 0);
        if (isInCheck(g)) {
            return g.whiteToMove ? BLACK_WIN : WHITE_WIN;
        } else {
            return DRAW;
        }
    }
}
