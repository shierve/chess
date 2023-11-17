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

bool isThreefoldRepetition(const Game &g) {
    if (g.fullMoveNumber >= 2) {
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

int searchEvalOnlyCaptures(Game &game, int depth = 0, int alpha = -INF, int beta = INF, u16 lastSquare = NO_SQUARE) {
    auto transpositionEntry = Transposition::table.getEntry(game.zobristHash);
    u32 bestMove = NO_MOVE;
    if (transpositionEntry != nullptr) {
        if (transpositionEntry->depth >= depth) {
            return transpositionEntry->score;
        }
        // Depth doesn't matter if we found a forced checkmate
        if (transpositionEntry->score >= WHITE_CHECKMATE_THRESHOLD || transpositionEntry->score <= BLACK_CHECKMATE_THRESHOLD) {
            return transpositionEntry->score;
        }
        bestMove = transpositionEntry->bestMove;
    }

    auto moves = Movegen::getCaptures(game);
    if (lastSquare != NO_SQUARE) {
        onlyMovesTo(moves, lastSquare);
    }

    if (moves.size() == 0) {
        if (isInCheck(game)) {
            auto allMoves = Movegen::getMoves(game);
            if (allMoves.size() == 0) {
                int eval = game.whiteToMove ? BLACK_WIN : WHITE_WIN;
                Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE);
                return eval;
            }
            else {
                int eval = staticEvaluation(game.board) + (game.whiteToMove ? -90 : 90); // if it ends in a check we reward it
                Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE);
            }
        } else {
            int eval = staticEvaluation(game.board);
            Transposition::table.updateEntry(game.zobristHash, eval, depth, NO_MOVE);
            return eval;
        }
    }



    orderMovesOnlyCaptures(moves, bestMove);
    if (game.whiteToMove) {
        int maxEval = staticEvaluation(game.board); // give possibility to not do stupid captures
        u32 bestMove = NO_MOVE;
        for (int i; i < moves.size(); i++) {
            auto unmakeInfo = game.makeMove(moves[i]);
            int eval = searchEvalOnlyCaptures(game, alpha, beta, lastSquare);
            if (eval > maxEval) {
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
        Transposition::table.updateEntry(game.zobristHash, maxEval, depth, bestMove);
        return maxEval;
    } else {
        int minEval = staticEvaluation(game.board);
        int bestMove = NO_MOVE;
        for (int i; i < moves.size(); i++) {
            auto unmakeInfo = game.makeMove(moves[i]);
            int eval = searchEvalOnlyCaptures(game, alpha, beta, lastSquare);
            if (eval < minEval) {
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
        Transposition::table.updateEntry(game.zobristHash, minEval, depth, bestMove);
        return minEval;
    }
}

Evaluation searchEval(Game &game, int depth, int currentDepth = 1, int alpha = -INF, int beta = INF, u16 lastSquare = -1) {
    if (isThreefoldRepetition(game)) {
        return Evaluation(DRAW, NO_MOVE);
    }
    auto transpositionEntry = Transposition::table.getEntry(game.zobristHash);
    u32 bestMove = NO_MOVE;
    if (transpositionEntry != nullptr) {
        if (transpositionEntry->depth >= depth) {
            return Evaluation(transpositionEntry->score, transpositionEntry->bestMove);
        }
        // Depth doesn't matter if we found a forced checkmate
        if (transpositionEntry->score >= WHITE_CHECKMATE_THRESHOLD || transpositionEntry->score <= BLACK_CHECKMATE_THRESHOLD) {
            return Evaluation(transpositionEntry->score, transpositionEntry->bestMove);
        }
        bestMove = transpositionEntry->bestMove;
    }

    if (depth == 0) {
        int staticEv = staticEvaluation(game.board);
        int capturesEv = searchEvalOnlyCaptures(game, 0, max(staticEv, alpha), beta);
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
        Evaluation maxEval = Evaluation(-INF, {});
        for (int i; i < moves.size(); i++) {
            auto unmakeInfo = game.makeMove(moves[i]);
            Evaluation eval = searchEval(game, depth - 1, currentDepth + 1, alpha, beta, Move::to(moves[i]));
            if (eval.score > maxEval.score) {
                if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
                    eval.score -= 1;
                }
                else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
                    eval.score += 1;
                }
                alpha = max(alpha, eval.score);
                maxEval = eval;
                maxEval.bestMove = moves[i];
                if (alpha >= beta) {
                    game.unmakeMove(moves[i], unmakeInfo);
                    break;
                }
            }
            game.unmakeMove(moves[i], unmakeInfo);
        }
        Transposition::table.updateEntry(game.zobristHash, maxEval.score, depth, maxEval.bestMove);
        return maxEval;
    } else {
        Evaluation minEval = Evaluation(INF, {});
        for (int i; i < moves.size(); i++) {
            auto unmakeInfo = game.makeMove(moves[i]);
            Evaluation eval = searchEval(game, depth - 1, currentDepth + 1, alpha, beta, Move::to(moves[i]));
            if (eval.score < minEval.score) {
                if (eval.score > WHITE_CHECKMATE_THRESHOLD) {
                    eval.score -= 1;
                }
                else if (eval.score < BLACK_CHECKMATE_THRESHOLD) {
                    eval.score += 1;
                }
                beta = min(beta, eval.score);
                minEval = eval;
                minEval.bestMove = moves[i];
                if (alpha >= beta) {
                    game.unmakeMove(moves[i], unmakeInfo);
                    break;
                }
            }
            game.unmakeMove(moves[i], unmakeInfo);
        }
        Transposition::table.updateEntry(game.zobristHash, minEval.score, depth, minEval.bestMove);
        return minEval;
    }
}

Evaluation iterativeDeepening(Game &game, int depth) {
    Evaluation eval = Evaluation(0, {});
    for (int d = 1; d <= depth; d++) {
        // cout << d << endl;
        eval = searchEval(game, d);
        if (eval.score > WHITE_CHECKMATE_THRESHOLD || eval.score < BLACK_CHECKMATE_THRESHOLD) {
            break;
        }
    }
    return eval;
}

Evaluation search(Game &game, int time_ms) {
    auto startTime = chrono::high_resolution_clock::now();

    Evaluation eval = Evaluation(0, {});
    int depth = 1;

    while (true) {
        eval = searchEval(game, depth);
        if (eval.score > WHITE_CHECKMATE_THRESHOLD || eval.score < BLACK_CHECKMATE_THRESHOLD) {
            break;
        }
        auto currentTime = chrono::high_resolution_clock::now();
        auto elapsedTime = chrono::duration_cast<chrono::milliseconds>(currentTime - startTime).count();
        if (elapsedTime >= time_ms) {
            break;
        }
        depth++;
    }

    cout << "Depth: " << depth << endl;

    return eval;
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
