#pragma once
#include <chrono>
#include <array>
#include <atomic>
#include "../evaluation/evaluation.cpp"
#include "../evaluation/moveordering.cpp"
#include "../utils/utils.cpp"
#include "../board/zobrist/transpositiontable.cpp"
#include "../utils/print.cpp"
#include "utils.cpp"

struct SearchResult {
    Evaluation eval;
    int depth;
    int nodes;
    int qnodes;
    int time;

    SearchResult(Evaluation eval, int depth, int nodes, int qnodes, int time) :
        eval(eval), depth(depth), nodes(nodes), qnodes(qnodes), time(time) {}

    SearchResult() : eval(Evaluation(NO_EVAL, NO_MOVE)), depth(0), nodes(0), qnodes(0), time(0) {}
};

const int Q_MAX_DEPTH = -7; // Maximum quiescence depth
const int MAX_EXTENSION = 8; // Maximum extension
const int NULL_MOVE_R = 2; // Moves to reduce when doing null move pruning
const int FUTILITY_MARGIN = 110; // Margin for futility pruning (d=1)
const int EXT_FUTILITY_MARGIN = 510; // Margin for extended futility pruning (d=2)
const int DELTA_MARGIN = 50; // Margin for delta pruning

namespace Search {
    chrono::high_resolution_clock::time_point startTime;
    int timer_ms = 0;
    int bestRootEval = NO_EVAL;
    u32 bestRootMove = NO_MOVE;
    int nodesVisited = 0;
    int qnodesVisited = 0;
    int timerQueries = 0;
    bool timedOver = false;
    atomic<bool> stopRequested = false; // Set by the UCI thread on "stop"

    bool timeOver() {
        // Only queries the clock every 1000 calls to save time
        if (timedOver) return true;
        if (stopRequested.load(memory_order_relaxed)) {
            timedOver = true;
            return true;
        }
        if (timerQueries++ < 1000 || timer_ms == 0) {
            return false;
        }
        timerQueries = 0;
        auto currentTime = chrono::high_resolution_clock::now();
        auto elapsedTime = chrono::duration_cast<chrono::milliseconds>(currentTime - startTime).count();
        timedOver = elapsedTime >= timer_ms;
        return timedOver;
    }

    int quiescenceSearch(Game &game, int depth = 0, int alpha = -INF, int beta = INF, const u32 &lastMove = NO_MOVE) {
        if (timeOver()) return NO_EVAL;
        if (insufficientMaterial(game.board)) return DRAW;
        qnodesVisited++;

        // Check transposition table
        // If it contains a score, return it
        // Otherwise we use the best move for move ordering
        u32 bestMove = NO_MOVE;
        auto transpositionLookup = Transposition::lookup(game.zobristHash, depth, alpha, beta);
        if (transpositionLookup.score != NO_EVAL) {
            return transpositionLookup.score;
        }
        if (transpositionLookup.bestMove != NO_MOVE) {
            bestMove = transpositionLookup.bestMove;
        }

        // Maximum quiescence depth
        if (depth < Q_MAX_DEPTH) {
            return staticEvaluation(game);
        }


        bool endgame = isEndgame(game);
        int staticEv = -INF;
        if (!game.isCheck) {
            // If not in check, we can use static evaluation to prune
            staticEv = staticEvaluation(game);
            alpha = max(alpha, staticEv);
            if (alpha >= beta) {
                return beta;
            }
            // Check if we can prune with big margin -> QUEEN value (delta pruning)
            int BIG_DELTA = 900;
            if (game.whiteToMove && (RANK_7 & game.board.WPawn)) BIG_DELTA = 900 + 775;
            if (!game.whiteToMove && (RANK_2 & game.board.BPawn)) BIG_DELTA = 900 + 775;
            if (staticEv + BIG_DELTA < alpha) {
                return alpha;
            }
        }

        // Generate and sort captures (or evasions if in check)
        auto moves = game.isCheck ? Movegen::getMoves(game) : Movegen::getCaptures(game);
        vector<int> seeValues;
        if (game.isCheck) {
            orderMoves(moves, game, depth, Move::to(lastMove), bestMove);
        } else {
            seeValues = orderCaptures(moves, game, Move::to(lastMove), bestMove);
        }
        // Check for immediate checkmates
        if (!game.isCheck && depth == 0) {
            auto checks = Movegen::getChecks(game);
            for (auto check : checks) {
                auto unmakeInfo = game.makeMove(check);
                if (Movegen::getMoves(game).empty()) {
                    game.unmakeMove(check, unmakeInfo);
                    return CHECKMATE;
                }
                game.unmakeMove(check, unmakeInfo);
            }
        }
        // Checkmate / Draw
        if (moves.empty()) {
            if (game.isCheck) {
                // Transposition::table.updateEntry(game.zobristHash, -CHECKMATE, depth, NO_MOVE, true);
                return -CHECKMATE;
            } else {
                int eval = staticEvaluation(game);
                // Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE, true);
                return eval;
            }
        }

        // Search moves
        int bestEval = game.isCheck ? -INF : staticEv;
        bestMove = NO_MOVE;
        for (int i = 0; i < moves.size(); i++) {
            auto move = moves[i];
            // delta pruning (not helping, TODO find out why)
            // if (!game.isCheck) {
            //     int eval = staticEv + seeValues[i] + DELTA_MARGIN;
            //     if (eval <= alpha && !endgame && !Move::promotedTo(move)) {
            //         continue;
            //     }
            // }
            auto unmakeInfo = game.makeMove(move);
            int eval = -quiescenceSearch(game, depth - 1, -beta, -alpha, move);
            game.unmakeMove(move, unmakeInfo);
            if (eval > bestEval && eval != NO_EVAL) {
                if (eval > CHECKMATE_THRESHOLD) eval -= 1;
                else if (eval < -CHECKMATE_THRESHOLD) eval += 1;
                bestEval = eval; bestMove = move;
                alpha = max(alpha, eval);
                if (alpha >= beta) {
                    break;
                }
            }
        }
        return bestEval;
    }

    template<bool IsRoot>
    Evaluation searchEval(Game &game, int depth, int alpha = -INF, int beta = INF, bool pv = true, const u32 &lastMove = NO_MOVE, bool nullMove = false, int extension = 0) {
        // We always want to return a move at the root
        if (!IsRoot) {
            if (timeOver()) return Evaluation(NO_EVAL, NO_MOVE);
            if (isRepetition(game)) return Evaluation(DRAW, NO_MOVE);
            if (game.halfMoveClock > 100) return Evaluation(DRAW, NO_MOVE);
            if (insufficientMaterial(game.board)) return Evaluation(DRAW, NO_MOVE);
        }
        nodesVisited++;
        // Check transposition table
        // If it contains a score, return it
        // Otherwise we use the best move for move ordering
        // (not at the root, which has to search to set bestRootMove)
        u32 bestMove = NO_MOVE;
        auto transpositionLookup = Transposition::lookup(game.zobristHash, depth, alpha, beta);
        if (!IsRoot && transpositionLookup.score != NO_EVAL) {
            return Evaluation(transpositionLookup.score, transpositionLookup.bestMove);
        }
        if (transpositionLookup.bestMove != NO_MOVE) {
            bestMove = transpositionLookup.bestMove;
        }

        // Qsearch when depth = 0
        if (depth == 0) {
            int qEv = quiescenceSearch(game, 0, alpha, beta, lastMove);
            return Evaluation(qEv, NO_MOVE);
        }

        auto moves = Movegen::getMoves(game);
        // Check for Checkmate / Draw
        if (moves.empty()) {
            auto eval = game.isCheck ?
                Evaluation(-CHECKMATE, NO_MOVE) : Evaluation(DRAW, NO_MOVE);
            Transposition::table.updateEntry(game.zobristHash, eval.score, depth, NO_MOVE, true);
            return eval;
        } else if (moves.size() == 1 && IsRoot) {
            return Evaluation(NO_EVAL, moves[0]);
        }

        // Null move pruning
        if ((depth > NULL_MOVE_R + 2) && !game.isCheck && !nullMove && !pv && !IsRoot) {
            if (not noNullMove(game)) {
                auto ui = game.makeNullMove();
                Evaluation eval = -searchEval<false>(game, depth - NULL_MOVE_R - 1, -beta, -beta + 1, false, NO_MOVE, true, extension);
                game.unmakeNullMove(ui);
                if (eval.score >= beta && eval.score != NO_EVAL && eval.score < CHECKMATE_THRESHOLD) {
                    return eval;
                }
            }
        }
        // Futility pruning
        else if (depth == 1 && !game.isCheck) {
            int sEv = staticEvaluation(game);
            if (sEv + FUTILITY_MARGIN < alpha) {
                vector<u32> nonQuietMoves;
                for (auto move : moves) {
                    if (!Move::isQuiet(move)) {
                        nonQuietMoves.push_back(move);
                    }
                }
                if (nonQuietMoves.empty()) {
                    Transposition::table.updateEntry(game.zobristHash, alpha, 1, NO_MOVE, false, true);
                    return Evaluation(alpha, NO_MOVE);
                }
                moves = nonQuietMoves;
            }
        }
        // Extended futility pruning
        else if (depth == 2 && !game.isCheck) {
            int sEv = staticEvaluation(game);
            if (sEv + EXT_FUTILITY_MARGIN < alpha) {
                vector<u32> nonQuietMoves;
                for (auto move : moves) {
                    if (!Move::isQuiet(move)) {
                        nonQuietMoves.push_back(move);
                    }
                }
                if (nonQuietMoves.empty()) {
                    Transposition::table.updateEntry(game.zobristHash, alpha, 2, NO_MOVE, false, true);
                    return Evaluation(alpha, NO_MOVE);
                }
                moves = nonQuietMoves;
            }
        }

        // Sort and Search moves
        u16 lastSquare = lastMove == NO_MOVE ? NO_SQUARE : Move::to(lastMove);
        auto see = orderMoves(moves, game, depth, lastSquare, bestMove);
        Evaluation bestEval = Evaluation(-INF, NO_MOVE);
        const int origAlpha = alpha;
        int i = 0;
        for (const auto &move : moves) {
            i++;
            Evaluation eval = Evaluation(NO_EVAL, NO_MOVE);
            int d = depth - 1;
            // Move extension
            int ext = IsRoot ? 0 : moveExtension(move, depth, see[i-1]);
            ext = min(MAX_EXTENSION - extension, ext);
            auto unmakeInfo = game.makeMove(move);
            if (i == 1) {
                // Principal variation search
                eval = -searchEval<false>(game, d + ext, -beta, -alpha, pv, move, false, extension + ext);
            } else {
                // Move Reductions for non PV nodes
                int r = reduce(game, move, see[i-1], depth, i, moves.size());
                // 1. Null window search (PVS)
                eval = -searchEval<false>(game, d - r + ext, -alpha - 1, -alpha, false, move, false, extension + ext);
                // 2. Search full window with reductions
                if (eval.score > alpha) {
                    eval = -searchEval<false>(game, d - r + ext, -beta, -alpha, false, move, false, extension + ext);
                }
                // 3. Search full window without reductions
                if (eval.score > alpha && r > 0) {
                    eval = -searchEval<false>(game, d + ext, -beta, -alpha, false, move, false, extension + ext);
                }
            }
            game.unmakeMove(move, unmakeInfo);

            if (eval.score > bestEval.score && eval.score != NO_EVAL) {
                if (eval.score > CHECKMATE_THRESHOLD) {
                    eval.score -= 1;
                } else if (eval.score < -CHECKMATE_THRESHOLD) {
                    eval.score += 1;
                }
                if constexpr (IsRoot) {
                    if (!timeOver()) {
                        // Keep best root moves to use them in case of time over
                        bestRootEval = eval.score;
                        bestRootMove = move;
                    }
                }
                alpha = max(alpha, eval.score);
                bestEval = eval;
                bestEval.bestMove = move;
                if (alpha >= beta) {
                    if (move == bestMove) break;
                    killerMove(move, depth, game.whiteToMove ? 1 : 0);
                    break;
                }
            }
        }
        // Update transposition table
        // alpha was raised in the loop, so bounds are classified against the original window.
        // A search cut short by the timer is incomplete, so it isn't stored.
        if (bestEval.score != -INF && !timedOver) {
            if (bestEval.score < beta && bestEval.score > origAlpha) {
                Transposition::table.updateEntry(game.zobristHash, bestEval.score, depth, bestEval.bestMove, true);
            } else if (alpha >= beta) {
                Transposition::table.updateEntry(game.zobristHash, beta, depth, bestEval.bestMove, false);
            } else if (bestEval.score <= alpha) {
                Transposition::table.updateEntry(game.zobristHash, alpha, depth, bestEval.bestMove, false, true);
            }
        }
        return bestEval;
    }

    // Entry point for searchEval
    Evaluation searchEval(Game &game, int depth, int alpha = -INF, int beta = INF) {
        for (int i = 0; i <= MAX_DEPTH; i++) {
            killerMoves[i][0] = 0;
            killerMoves[i][1] = 0;
        }
        if (game.whiteToMove) {
            return searchEval<true>(game, depth, alpha, beta, true);
        } else {
            auto eval = -searchEval<true>(game, depth, -beta, -alpha, true);
            return eval;
        }
    }

    void clearHistory() {
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 7; j++) {
                for (int k = 0; k < 64; k++) {
                    history[i][j][k] = 0;
                }
            }
        }
    }

    // Searches up to depth and returns the best evaluation found (No time limit)
    // No aspiration windows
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

    // Searches for a given time (0 = no limit) or up to maxDepth, whichever comes first.
    // Also stops on a UCI "stop". Always returns a legal move if there is one.
    // The score is from the side to move's point of view.
    SearchResult search(Game &game, int time_ms, int maxDepth = MAX_DEPTH) {
        maxDepth = min(maxDepth, MAX_DEPTH);
        startTime = chrono::high_resolution_clock::now();
        timer_ms = time_ms;
        timerQueries = 0;
        nodesVisited = 0;
        qnodesVisited = 0;
        timedOver = false;
        bestRootEval = NO_EVAL;
        bestRootMove = NO_MOVE;
        clearHistory();

        // No legal moves, or only one: nothing to search
        auto legalMoves = Movegen::getMoves(game);
        if (legalMoves.size() <= 1) {
            int score = legalMoves.empty() ? (game.isCheck ? -CHECKMATE : DRAW) : staticEvaluation(game);
            u32 move = legalMoves.empty() ? NO_MOVE : legalMoves[0];
            int time = chrono::duration_cast<chrono::milliseconds>(chrono::high_resolution_clock::now() - startTime).count();
            return SearchResult(Evaluation(score, move), 0, 0, 0, time);
        }

        // Iterative deepening
        int depth = 1;
        bool timedOut = false;
        Evaluation eval = Evaluation(NO_EVAL, NO_MOVE);
        while (true) {
            int alpha = (depth > 2) ? eval.score - 50 : -INF;
            int beta = (depth > 2) ? eval.score + 50 : INF;
            bool found = false;

            // Aspiration windows (Direct research for now -> Could experiment with more levels)
            for (int i = 0; i <= 1 && !found; i++) {
                if (i == 1) {
                    alpha = -INF;
                    beta = INF;
                }

                eval = searchEval(game, depth, alpha, beta);
                if (timeOver()) {
                    break;
                }
                if (eval.score < beta && eval.score > alpha) {
                    found = true;
                }
            }
            if (timeOver()) {
                timedOut = true;
                break;
            }

            // bestRootEval and bestRootMove already hold this iteration's result
            if (eval.score > CHECKMATE_THRESHOLD || eval.score < -CHECKMATE_THRESHOLD || depth >= maxDepth) {
                break;
            }
            depth++;
        }
        if (timedOut && depth > 1) depth--; // Report the last completed depth

        // If the timer fired before any root move finished, still play a legal move
        if (find(legalMoves.begin(), legalMoves.end(), bestRootMove) == legalMoves.end()) {
            bestRootMove = legalMoves[0];
            bestRootEval = staticEvaluation(game);
        }

        Evaluation bestEval = Evaluation(bestRootEval, bestRootMove);

        timer_ms = 0;
        bestRootEval = NO_EVAL;
        bestRootMove = NO_MOVE;
        timerQueries = 0;
        timedOver = false;

        int time = chrono::duration_cast<chrono::milliseconds>(chrono::high_resolution_clock::now() - startTime).count();

        return SearchResult(bestEval, depth, nodesVisited + qnodesVisited, qnodesVisited, time);
    }

    // Searches up to depth and returns the Search Result (No time limit)
    SearchResult searchDepth(Game &game, int depth) {
        return search(game, 0, depth);
    }
}
