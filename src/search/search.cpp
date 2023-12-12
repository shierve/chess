#pragma once
#include <chrono>
#include <array>
#include "../evaluation/evaluation.cpp"
#include "../evaluation/moveordering.cpp"
#include "../utils/utils.cpp"
#include "../board/zobrist/transpositiontable.cpp"

struct SearchResult {
    Evaluation eval;
    int depth;
    int nodes;
    int qnodes;
    int time;

    SearchResult(Evaluation eval, int depth, int nodes, int qnodes, int time) :
        eval(eval), depth(depth), nodes(nodes), qnodes(qnodes), time(time) {}
};

const int MAX_DEPTH = 64;
const int Q_MAX_DEPTH = -8;
const int MAX_EXTENSION = 10;
const int NULL_MOVE_R = 2;
const int FUTILITY_MARGIN = 110;
const int DELTA_MARGIN = 200;

namespace Search {
    chrono::high_resolution_clock::time_point startTime;
    int timer_ms = 0;
    int bestRootEval = NO_EVAL;
    u32 bestRootMove = NO_MOVE;
    int nodesVisited = 0;
    int qnodesVisited = 0;
    int timerQueries = 0;
    bool timedOver = false;

    array<vector<u32>, MAX_DEPTH> killerMoves;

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

    int quiescenceSearch(Game &game, int depth = 0, int alpha = -INF, int beta = INF, const u32 &lastMove = NO_MOVE) {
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
        qnodesVisited++;
        if (insufficientMaterial(game.board)) {
            Transposition::table.updateEntry(game.zobristHash, DRAW, depth, NO_MOVE);
            return DRAW;
        }
        if (depth < Q_MAX_DEPTH) {
            int eval = staticEvaluation(game.board, game.whiteToMove);
            Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE);
            return eval;
        }

        bool endgame = noDelta(game.board);

        int staticEv = -INF;
        if (!game.isCheck) {
            staticEv = staticEvaluation(game.board, game.whiteToMove);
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
        if (game.isCheck) {
            orderMoves(moves, game, Move::to(lastMove), bestMove);
        } else {
            orderCaptures(moves, game, Move::to(lastMove), bestMove);
        }
        if (moves.empty()) {
            if (game.isCheck) {
                Transposition::table.updateEntry(game.zobristHash, -CHECKMATE, depth, NO_MOVE);
                return -CHECKMATE;
            } else {
                int eval = staticEvaluation(game.board, game.whiteToMove);
                Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE);
                return eval;
            }
        }

        int bestEval = game.isCheck ? -INF : staticEv;
        bestMove = NO_MOVE;
        bool moveFound = false;
        for (const auto &move : moves) {
            // delta pruning
            if (!game.isCheck) {
                int eval = staticEv + basePieceValue[Move::pieceCaptured(move)].opening + DELTA_MARGIN;
                if (eval <= alpha && !endgame && !Move::promotedTo(move)) {
                    continue;
                }
            }
            auto unmakeInfo = game.makeMove(move);
            int eval = quiescenceSearch(game, depth - 1, -beta, -alpha, Move::to(move));
            eval = -eval;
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

    template<bool IsRoot>
    Evaluation searchEval(Game &game, int depth, int alpha = -INF, int beta = INF, const u32 &lastMove = NO_MOVE, bool nullMove = false, int extension = 0) {
        if (timeOver()) {
            return Evaluation(NO_EVAL, NO_MOVE);
        }
        if (isThreefoldRepetition(game)) {
            return Evaluation(DRAW, NO_MOVE);
        }
        if (game.halfMoveClock >= 100) {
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
        // Null move pruning
        if ((depth > NULL_MOVE_R + 1) && !game.isCheck && !nullMove && !IsRoot) {
            if (not noNullMove(game.board, game.whiteToMove)) {
                auto ui = game.makeNullMove();
                Evaluation eval = searchEval<false>(game, depth - NULL_MOVE_R - 1, -beta, -alpha, NO_MOVE, true, extension);
                eval.score = -eval.score;
                game.unmakeNullMove(ui);
                if (eval.score >= beta && eval.score != NO_EVAL) {
                    Transposition::table.updateEntry(game.zobristHash, eval.score, depth, NO_MOVE);
                    return eval;
                }
            }
        }

        auto moves = Movegen::getMoves(game);
        // Futility pruning
        if (depth == 1 && !game.isCheck && !moves.empty()) {
            int staticEv = staticEvaluation(game.board, game.whiteToMove);
            if (staticEv + FUTILITY_MARGIN < alpha) {
                vector<u32> nonQuietMoves;
                for (auto move : moves) {
                    if (!isQuietMove(move, game.whiteToMove, game.board)) {
                        nonQuietMoves.push_back(move);
                    }
                }
                if (nonQuietMoves.empty()) {
                    int qEv = quiescenceSearch(game, 0, alpha, beta, lastMove);
                    Transposition::table.updateEntry(game.zobristHash, qEv, 1, NO_MOVE);
                    return Evaluation(qEv, NO_MOVE);
                }
                moves = nonQuietMoves;
            }
        }
        // Checkmate / Draw
        if (moves.empty()) {
            auto eval = game.isCheck ?
                Evaluation(-CHECKMATE, NO_MOVE) : Evaluation(DRAW, NO_MOVE);
            Transposition::table.updateEntry(game.zobristHash, eval.score, depth, NO_MOVE);
            return eval;
        }

        orderMoves(moves, game, lastSquare, bestMove, killerMoves[depth]);
        Evaluation bestEval = Evaluation(-INF, NO_MOVE);
        int i = 0;
        for (const auto &move : moves) {
            i++;
            Evaluation eval = Evaluation(NO_EVAL, NO_MOVE);
            if (i > 3 && depth >= 3 && !game.isCheck && !Move::promotedTo(move) && !Move::pieceCaptured(move)) {
                // Late move reduction
                auto unmakeInfo = game.makeMove(move);
                eval = searchEval<false>(game, depth - 2, -beta, -alpha, move, false, extension);
                eval.score = -eval.score;
                if (eval.score > alpha) {
                    eval = searchEval<false>(game, depth - 1, -beta, -alpha, move, false, extension);
                    eval.score = -eval.score;
                }
                game.unmakeMove(move, unmakeInfo);
            } else {
                auto unmakeInfo = game.makeMove(move);
                eval = searchEval<false>(game, depth - 1, -beta, -alpha, move, false, extension);
                eval.score = -eval.score;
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
        qnodesVisited = 0;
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

        return SearchResult(bestEval, depth, nodesVisited + qnodesVisited, qnodesVisited, time);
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
        if (g.isCheck) {
            if (g.halfMoveClock < 100) return g.whiteToMove ? -CHECKMATE : CHECKMATE;
            else return DRAW;
        } else {
            return DRAW;
        }
    }
}
