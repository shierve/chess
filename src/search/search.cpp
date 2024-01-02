#pragma once
#include <chrono>
#include <array>
#include "../evaluation/evaluation.cpp"
#include "../evaluation/moveordering.cpp"
#include "../utils/utils.cpp"
#include "../board/zobrist/transpositiontable.cpp"
#include "../utils/print.cpp"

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

const int MAX_DEPTH = 64;
const int Q_MAX_DEPTH = -8;
const int MAX_EXTENSION = 10;
const int NULL_MOVE_R = 2;
const int FUTILITY_MARGIN = 110;
const int DELTA_MARGIN = 110;

namespace Search {
    chrono::high_resolution_clock::time_point startTime;
    int timer_ms = 0;
    int bestRootEval = NO_EVAL;
    u32 bestRootMove = NO_MOVE;
    int nodesVisited = 0;
    int qnodesVisited = 0;
    int timerQueries = 0;
    bool timedOver = false;

    array<array<u32, 2>, MAX_DEPTH> killerMoves;
    int history[2][7][64] = {0}; // [color][piece][square]

    bool timeOver() {
        if (timedOver) return true;
        if (timerQueries++ < 1000 || timer_ms == 0) {
            return false;
        }
        timerQueries = 0;
        auto currentTime = chrono::high_resolution_clock::now();
        auto elapsedTime = chrono::duration_cast<chrono::milliseconds>(currentTime - startTime).count();
        timedOver = elapsedTime >= timer_ms;
        return timedOver;
    }

    // Checks for a single repetition
    bool isRepetition(const Game &g) {
        if (g.history.size() >= 2) {
            int repetitions = 0;
            int size = g.history.size();
            for (int i = 2; i <= g.halfMoveClock; i+=2) {
                if (g.history[size - i] == g.zobristHash) {
                    return true;
                }
            }
        }
        return false;
    }

    // Checks for actual threefold repetition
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

    void killerMove(const u32 &move, const int &depth, const int &color) {
        if (Move::pieceCaptured(move)) return;
        killerMoves[depth][get_bit(move, 12) ? 1 : 0] = move;
        history[color][Move::pieceMoved(move)][Move::to(move)] += depth * depth;
    }

    int quiescenceSearch(Game &game, int depth = 0, int alpha = -INF, int beta = INF, const u32 &lastMove = NO_MOVE) {
        if (timeOver()) return NO_EVAL;
        if (insufficientMaterial(game.board)) return DRAW;

        u32 bestMove = NO_MOVE;
        auto transpositionLookup = Transposition::lookup(game.zobristHash, depth, alpha, beta);
        if (transpositionLookup.score != NO_EVAL) {
            return transpositionLookup.score;
        }
        if (transpositionLookup.bestMove != NO_MOVE) {
            bestMove = transpositionLookup.bestMove;
        }

        qnodesVisited++;
        if (depth < Q_MAX_DEPTH) {
            int eval = staticEvaluation(game, game.board, game.whiteToMove);
            return eval;
        }

        bool endgame = noDelta(game);
        int staticEv = -INF;
        if (!game.isCheck) {
            staticEv = staticEvaluation(game, game.board, game.whiteToMove);
            alpha = max(alpha, staticEv);
            if (alpha >= beta) {
                return alpha;
            }
            // Check if can prune with big margin -> QUEEN value (delta pruning)
            int BIG_DELTA = 900;
            if (game.whiteToMove && (RANK_7 & game.board.WPawn)) BIG_DELTA = 900 + 775;
            if (!game.whiteToMove && (RANK_2 & game.board.BPawn)) BIG_DELTA = 900 + 775;
            if (staticEv + BIG_DELTA < alpha) {
                return alpha;
            }
        }

        auto moves = game.isCheck ? Movegen::getMoves(game) : Movegen::getCaptures(game); // evasions if in check
        vector<int> seeValues;
        if (game.isCheck) {
            orderMoves(moves, game, Move::to(lastMove), bestMove);
        } else {
            seeValues = orderCaptures(moves, game, Move::to(lastMove), bestMove);
        }
        if (moves.empty()) {
            if (game.isCheck) {
                Transposition::table.updateEntry(game.zobristHash, -CHECKMATE, depth, NO_MOVE, true);
                return -CHECKMATE;
            } else {
                int eval = staticEvaluation(game, game.board, game.whiteToMove);
                Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE, true);
                return eval;
            }
        }

        int bestEval = game.isCheck ? -INF : staticEv;
        bestMove = NO_MOVE;
        bool moveFound = false;
        for (int i = 0; i < moves.size(); i++) {
            auto move = moves[i];
            // delta pruning
            if (!game.isCheck) {
                // int eval = staticEv + SEE::captureSee(game, move) + DELTA_MARGIN;
                int eval = staticEv + seeValues[i] + DELTA_MARGIN;
                if (eval <= alpha && !endgame && !Move::promotedTo(move)) {
                    continue;
                }
            }
            auto unmakeInfo = game.makeMove(move);
            int eval = -quiescenceSearch(game, depth - 1, -beta, -alpha, Move::to(move));
            game.unmakeMove(move, unmakeInfo);
            if (eval > bestEval && eval != NO_EVAL) {
                if (eval > CHECKMATE_THRESHOLD) eval -= 1;
                else if (eval < -CHECKMATE_THRESHOLD) eval += 1;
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
            if (bestEval < beta && bestEval > alpha) {
                Transposition::table.updateEntry(game.zobristHash, bestEval, depth, bestMove, true);
            } else if (alpha >= beta) {
                Transposition::table.updateEntry(game.zobristHash, beta, depth, bestMove, false, false);
            } else if (bestEval <= alpha) {
                Transposition::table.updateEntry(game.zobristHash, alpha, depth, bestMove, false, true);
            }
        }
        return bestEval;
    }

    template<bool IsRoot>
    Evaluation searchEval(Game &game, int depth, int alpha = -INF, int beta = INF, bool pv = true, const u32 &lastMove = NO_MOVE, bool nullMove = false, int extension = 0) {
        if (timeOver()) return Evaluation(NO_EVAL, NO_MOVE);
        if (isRepetition(game)) return Evaluation(DRAW, NO_MOVE);
        if (game.halfMoveClock >= 100) return Evaluation(DRAW, NO_MOVE);
        if (insufficientMaterial(game.board)) return Evaluation(DRAW, NO_MOVE);
        // Transposition table
        u32 bestMove = NO_MOVE;
        auto transpositionLookup = Transposition::lookup(game.zobristHash, depth, alpha, beta);
        if (transpositionLookup.score != NO_EVAL) {
            return Evaluation(transpositionLookup.score, transpositionLookup.bestMove);
        }
        if (transpositionLookup.bestMove != NO_MOVE) {
            bestMove = transpositionLookup.bestMove;
        }

        nodesVisited++;
        u16 lastSquare = lastMove == NO_MOVE ? NO_SQUARE : Move::to(lastMove);
        // Qsearch
        if (depth == 0) {
            if ((game.isCheck or Move::promotedTo(lastMove) or Move::isEvasion(lastMove)) && extension < MAX_EXTENSION) {
                depth += 1;
                extension += 1;
            } else {
                int qEv = quiescenceSearch(game, 0, alpha, beta, lastMove);
                return Evaluation(qEv, NO_MOVE);
            }
        }

        auto moves = Movegen::getMoves(game);
        // Checkmate / Draw
        if (moves.empty()) {
            auto eval = game.isCheck ?
                Evaluation(-CHECKMATE, NO_MOVE) : Evaluation(DRAW, NO_MOVE);
            Transposition::table.updateEntry(game.zobristHash, eval.score, depth, NO_MOVE, true);
            return eval;
        }
        // Null move pruning (Evaluate if worth it)
        if ((depth > NULL_MOVE_R + 1) && !game.isCheck && !nullMove && !pv && !IsRoot) {
            if (not noNullMove(game)) {
                auto ui = game.makeNullMove();
                Evaluation eval = -searchEval<false>(game, depth - NULL_MOVE_R - 1, -beta, -beta + 1, false, NO_MOVE, true, extension);
                game.unmakeNullMove(ui);
                if (
                    eval.score >= beta && eval.score != NO_EVAL // && eval.score < 1000
                ) {
                    return eval;
                }
            }
        }
        // Futility pruning (Slows down? -> staticev instead of qsearch?)
        // if (depth == 1 && !game.isCheck) {
        //     int qEv = quiescenceSearch(game, 0, alpha, beta, lastMove);
        //     if (qEv != NO_EVAL && qEv + FUTILITY_MARGIN < alpha) {
        //         vector<u32> nonQuietMoves;
        //         for (auto move : moves) {
        //             if (!isQuietMove(move, game.whiteToMove, game.board)) {
        //                 nonQuietMoves.push_back(move);
        //             }
        //         }
        //         if (nonQuietMoves.empty()) {
        //             return Evaluation(qEv, NO_MOVE);
        //         }
        //         moves = nonQuietMoves;
        //     }
        // }

        orderMoves(moves, game, lastSquare, bestMove, killerMoves[depth], history);
        Evaluation bestEval = Evaluation(-INF, NO_MOVE);
        int i = 0;
        for (const auto &move : moves) {
            i++;
            Evaluation eval = Evaluation(NO_EVAL, NO_MOVE);
            if (i == 1) {
                auto unmakeInfo = game.makeMove(move);
                eval = -searchEval<false>(game, depth - 1, -beta, -alpha, true, move, false, extension);
                game.unmakeMove(move, unmakeInfo);
            } else {
                int reduce = 1;
                if (i > 3 && depth >= 3 && !game.isCheck && !Move::promotedTo(move) && !Move::pieceCaptured(move)) {
                    // Late move reduction: reduce more very bad moves?
                    reduce = 2;
                }
                auto unmakeInfo = game.makeMove(move);
                eval = -searchEval<false>(game, depth - reduce, -alpha - 1, -alpha, false, move, false, extension);
                if (eval.score > alpha && eval.score < beta) {
                    eval = -searchEval<false>(game, depth - 1, -beta, -alpha, false, move, false, extension);
                }
                game.unmakeMove(move, unmakeInfo);
            }

            if (eval.score > bestEval.score && eval.score != NO_EVAL) {
                if constexpr (IsRoot) {
                    if (!timeOver()) {
                        bestRootEval = eval.score;
                        bestRootMove = move;
                    }
                }
                if (eval.score > CHECKMATE_THRESHOLD) {
                    eval.score -= 1;
                } else if (eval.score < -CHECKMATE_THRESHOLD) {
                    eval.score += 1;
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
        if (bestEval.score != -INF) {
            if (bestEval.score < beta && bestEval.score > alpha) {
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
        for (int i = 0; i < MAX_DEPTH; i++) {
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

    SearchResult searchDepth(Game &game, int depth) {
        startTime = chrono::high_resolution_clock::now();
        timer_ms = 0;
        bestRootEval = NO_EVAL;
        bestRootMove = NO_MOVE;

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 7; j++) {
                for (int k = 0; k < 64; k++) {
                    history[i][j][k] = 0;
                }
            }
        }

        Evaluation eval = Evaluation(NO_EVAL, NO_MOVE);
        for (int d = 1; d <= depth; d++) {
            int alpha = (d > 2) ? eval.score - 50 : -INF;
            int beta = (d > 2) ? eval.score + 50 : INF;
            bool found = false;

            // Aspiration windows (Direct research for now -> Could experiment with more levels)
            for (int i = 0; i <= 1 && !found; i++) {
                if (i == 1) {
                    alpha = -INF;
                    beta = INF;
                }

                eval = searchEval(game, d, alpha, beta);
                if (eval.score < beta && eval.score > alpha) {
                    found = true;
                }
            }
            // eval = searchEval(game, d, alpha, beta);
        }
        int time = chrono::duration_cast<chrono::milliseconds>(chrono::high_resolution_clock::now() - startTime).count();

        return SearchResult(eval, depth, nodesVisited + qnodesVisited, qnodesVisited, time);
    }

    SearchResult search(Game &game, int time_ms) {
        startTime = chrono::high_resolution_clock::now();
        timer_ms = time_ms;
        timerQueries = 0;
        nodesVisited = 0;
        qnodesVisited = 0;
        timedOver = false;
        bestRootEval = NO_EVAL;
        bestRootMove = NO_MOVE;

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 7; j++) {
                for (int k = 0; k < 64; k++) {
                    history[i][j][k] = 0;
                }
            }
        }

        int depth = 1;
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

        return SearchResult(bestEval, depth, nodesVisited + qnodesVisited, qnodesVisited, time);
    }
}
