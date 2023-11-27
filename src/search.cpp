#pragma once
#include <chrono>
#include "evaluation.cpp"
#include "print.cpp"

struct SearchResult {
    Evaluation eval;
    int depth;
    int nodes;
    int time;

    SearchResult(Evaluation eval, int depth, int nodes, int time) :
        eval(eval), depth(depth), nodes(nodes),  time(time) {}
};

const int MAX_DEPTH = 64;
const int Q_MAX_DEPTH = -8;

namespace Search {
    chrono::high_resolution_clock::time_point startTime;
    int timer_ms = 0;
    int bestRootEval = NO_EVAL;
    u32 bestRootMove = NO_MOVE;
    int nodesVisited = 0;
    int timerQueries = 0;
    bool timedOver = false;

    array<vector<u32>, MAX_DEPTH> killerMoves;

    bool timeOver() {
        if (timedOver) return true;
        if (timer_ms == 0 || timerQueries++ < 100) {
            return false;
        }
        timerQueries = 0;
        auto currentTime = chrono::high_resolution_clock::now();
        auto elapsedTime = chrono::duration_cast<chrono::milliseconds>(currentTime - startTime).count();
        timedOver = elapsedTime >= timer_ms;
        return timedOver;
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
        auto transpositionEntry = Transposition::table.getEntry(game.zobristHash);
        u32 bestMove = NO_MOVE;
        if (transpositionEntry != nullptr) {
            if (transpositionEntry->depth >= depth) {
                return transpositionEntry->score;
            }
            bestMove = transpositionEntry->bestMove;
        }
        nodesVisited++;
        if (insufficientMaterial(game.board)) {
            Transposition::table.updateEntry(game.zobristHash, DRAW, depth, NO_MOVE);
            return DRAW;
        }
        if (depth < Q_MAX_DEPTH) {
            int eval = staticEvaluation(game.board);
            if (!game.whiteToMove) eval = -eval;
            Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE);
            return eval;
        }

        bool isCheck = isInCheck(game);

        auto moves = isCheck ? Movegen::getMoves(game) : Movegen::getCaptures(game); // evasions if in check
        if (moves.empty()) {
            if (isCheck) {
                Transposition::table.updateEntry(game.zobristHash, -CHECKMATE, depth, NO_MOVE);
                return -CHECKMATE;
            } else {
                int eval = staticEvaluation(game.board);
                if (!game.whiteToMove) eval = -eval;
                Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE);
                return eval;
            }
        }

        if (isCheck) {
            orderMoves(moves, lastSquare, bestMove);
        } else {
            orderCaptures(moves, lastSquare, bestMove);
        }

        int bestEval = -INF;
        bestMove = NO_MOVE;
        bool moveFound = false;
        if (!isCheck) {
            int staticEv = staticEvaluation(game.board);
            if (!game.whiteToMove) staticEv = -staticEv;
            bestEval = staticEv;
            alpha = max(alpha, staticEv);
            if (alpha >= beta) {
                return staticEv;
            }
        }

        for (const auto &move : moves) {
            auto unmakeInfo = game.makeMove(move);
            int eval = quiescenceSearch(game, depth - 1, -beta, -alpha, Move::to(move));
            game.unmakeMove(move, unmakeInfo);
            if (eval > bestEval && eval != NO_EVAL) {
                if (eval > CHECKMATE_THRESHOLD) {
                    eval -= 1;
                    Transposition::table.updateEntry(game.zobristHash, eval, depth, move);
                    return eval;
                } else if (eval < -CHECKMATE_THRESHOLD) {
                    eval += 1;
                }
                bestEval = eval;
                bestMove = move;
                moveFound = true;
                alpha = max(alpha, eval);
                if (alpha >= beta) {
                    break;
                }
            }
        }
        if (moveFound) {
            Transposition::table.updateEntry(game.zobristHash, bestEval, depth, bestMove);
        }
        return bestEval;
    }

    // Do not call directly
    template<bool IsRoot>
    Evaluation searchEval(Game &game, int depth, int alpha = -INF, int beta = INF, u16 lastSquare = NO_SQUARE) {
        if (timeOver()) {
            return Evaluation(NO_EVAL, NO_MOVE);
        }
        if (isThreefoldRepetition(game)) {
            return Evaluation(DRAW, NO_MOVE);
        }
        // Transposition table
        auto transpositionEntry = Transposition::table.getEntry(game.zobristHash);
        u32 bestMove = NO_MOVE;
        if (transpositionEntry != nullptr) {
            if (transpositionEntry->depth >= depth) {
                return Evaluation(transpositionEntry->score, transpositionEntry->bestMove);
            }
            bestMove = transpositionEntry->bestMove;
        }
        nodesVisited++;
        if (insufficientMaterial(game.board)) {
            Transposition::table.updateEntry(game.zobristHash, DRAW, depth, NO_MOVE);
            return Evaluation(DRAW, NO_MOVE);
        }
        // Qsearch
        if (depth == 0) {
            int staticEv = staticEvaluation(game.board);
            int qEv = quiescenceSearch(game, 0, max(staticEv, alpha), min(staticEv, beta), lastSquare);
            if (!game.whiteToMove) staticEv = -staticEv;
            int eval = max(staticEv, qEv);
            return Evaluation(eval, NO_MOVE);
        }
        // Checkmate / Draw
        auto moves = Movegen::getMoves(game);
        if (moves.empty()) {
            auto eval = isInCheck(game) ? Evaluation(-CHECKMATE, NO_MOVE) : Evaluation(DRAW, NO_MOVE);
            Transposition::table.updateEntry(game.zobristHash, eval.score, depth, NO_MOVE);
            return eval;
        }

        orderMoves(moves, lastSquare, bestMove, killerMoves[depth]);
        Evaluation bestEval = Evaluation(-INF, NO_MOVE);
        for (const auto &move : moves) {
            auto unmakeInfo = game.makeMove(move);
            Evaluation eval = searchEval<false>(game, depth - 1, -beta, -alpha, Move::to(move));
            eval.score = -eval.score;
            game.unmakeMove(move, unmakeInfo);

            if (eval.score > bestEval.score && eval.score != NO_EVAL) {
                if constexpr (IsRoot) {
                    if (!timeOver()) {
                        bestRootEval = eval.score;
                        bestRootMove = move;
                    }
                }
                if (eval.score > CHECKMATE_THRESHOLD) {
                    eval.score -= 1;
                    eval.bestMove = move;
                    Transposition::table.updateEntry(game.zobristHash, eval.score, depth, move);
                    return eval;
                } else if (eval.score < -CHECKMATE_THRESHOLD) {
                    eval.score += 1;
                }
                alpha = max(alpha, eval.score);
                bestEval = eval;
                bestEval.bestMove = move;
                if (alpha >= beta) {
                    if (killerMoves[depth].empty()) killerMoves[depth].push_back(move);
                    else {
                        if (killerMoves[depth][0] != move) {
                            if (killerMoves[depth].size() == 2) {
                                if (killerMoves[depth][1] != move) killerMoves[depth][1] = move;
                            } else killerMoves[depth].push_back(move);
                        }
                    }
                    break;
                }
            }
        }
        if (bestEval.score != -INF) {
            Transposition::table.updateEntry(game.zobristHash, bestEval.score, depth, bestEval.bestMove);
        }
        return bestEval;
    }

    // Entry point for searchEval
    Evaluation searchEval(Game &game, int depth) {
        for (int i = 0; i < MAX_DEPTH; i++) {
            killerMoves[i].clear();
        }
        if (game.whiteToMove) {
            return searchEval<true>(game, depth);
        } else {
            auto eval = searchEval<true>(game, depth);
            eval.score = -eval.score;
            return eval;
        }
    }

    // Do not call directly -> will not return shortest mate without iterative deepening
    Evaluation findMateIn(Game &game, int depth, int alpha = -INF, int beta = INF) {
        if (timeOver()) {
            return Evaluation(DRAW, NO_MOVE);
        }
        if (isThreefoldRepetition(game)) {
            return Evaluation(DRAW, NO_MOVE);
        }
        u32 bestMove = NO_MOVE;
        auto transpositionEntry = Transposition::table.getEntry(game.zobristHash);
        if (transpositionEntry != nullptr) {
            if (transpositionEntry->depth >= depth) {
                return Evaluation(transpositionEntry->score, transpositionEntry->bestMove);
            }
            bestMove = transpositionEntry->bestMove;
        }
        nodesVisited++;
        if (insufficientMaterial(game.board)) {
            Transposition::table.updateEntry(game.zobristHash, DRAW, depth, NO_MOVE);
            return Evaluation(DRAW, NO_MOVE);
        }

        auto moves = Movegen::getMoves(game);

        if (moves.size() == 0 && isInCheck(game)) {
            return Evaluation(game.whiteToMove ? -CHECKMATE : CHECKMATE, NO_MOVE);
        }
        if (depth == 0) {
            return Evaluation(DRAW, NO_MOVE);
        }
        if (moves.size() == 0) {
            auto eval = Evaluation(DRAW, NO_MOVE);
            Transposition::table.updateEntry(game.zobristHash, eval.score, depth, NO_MOVE);
            return eval;
        }

        orderMovesSimple(moves, bestMove);
        int bestEval = -INF;
        bestMove = NO_MOVE;
        for (const auto &move : moves) {
            auto unmakeInfo = game.makeMove(move);
            Evaluation eval = findMateIn(game, depth - 1, alpha, beta);
            game.unmakeMove(move, unmakeInfo);
            if (eval.score > bestEval) {
                if (eval.score > CHECKMATE_THRESHOLD) {
                    eval.score -= 1;
                    Transposition::table.updateEntry(game.zobristHash, eval.score, depth, move);
                    return eval;
                }
                else if (eval.score < -CHECKMATE_THRESHOLD) {
                    eval.score += 1;
                }
                bestEval = eval.score;
                bestMove = move;
                alpha = max(alpha, eval.score);
                if (alpha >= beta) {
                    break;
                }
            }
        }
        Transposition::table.updateEntry(game.zobristHash, bestEval, depth, bestMove);
        return Evaluation(bestEval, bestMove);
    }

    Evaluation findMate(Game &game, int maxDepth) {
        Transposition::table.clear();
        Evaluation eval = Evaluation(DRAW, NO_MOVE);
        for (int d = 1; d <= maxDepth; d++) {
            eval = findMateIn(game, d);
            if (!game.whiteToMove) eval.score = -eval.score;
            if (eval.score > CHECKMATE_THRESHOLD || eval.score < -CHECKMATE_THRESHOLD) {
                break;
            }
        }
        return eval;
    }

    Evaluation iterativeDeepening(Game &game, int depth) {
        Transposition::table.clear();
        Evaluation eval = Evaluation(0, NO_MOVE);
        for (int d = 1; d <= depth; d++) {
            eval = searchEval(game, d);
            if (eval.score > CHECKMATE_THRESHOLD || eval.score < -CHECKMATE_THRESHOLD) {
                break;
            }
        }
        return eval;
    }

    SearchResult search(Game &game, int time_ms) {
        startTime = chrono::high_resolution_clock::now();
        Transposition::table.clear();
        timer_ms = time_ms;
        timerQueries = 0;
        nodesVisited = 0;
        timedOver = false;
        bestRootEval = NO_EVAL;
        bestRootMove = NO_MOVE;

        bool timedOut = false;
        int depth = 1;
        while (true) {
            Evaluation eval = searchEval(game, depth);
            if (timeOver()) {
                timedOut = true;
                break;
            }
            if (eval.score > CHECKMATE_THRESHOLD || eval.score < -CHECKMATE_THRESHOLD || depth >= MAX_DEPTH) {
                bestRootEval = eval.score;
                bestRootMove = eval.bestMove;
                break;
            }
            depth++;
        }

        Evaluation bestEval = Evaluation(bestRootEval, bestRootMove);

        timer_ms = 0;
        bestRootEval = NO_EVAL;
        bestRootMove = NO_MOVE;
        timerQueries = 0;
        timedOver = false;

        int time = chrono::duration_cast<chrono::milliseconds>(chrono::high_resolution_clock::now() - startTime).count();

        return SearchResult(bestEval, depth, nodesVisited, time);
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
            return g.whiteToMove ? -CHECKMATE : CHECKMATE;
        } else {
            return DRAW;
        }
    }
}
