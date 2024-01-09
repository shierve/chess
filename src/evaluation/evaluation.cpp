#pragma once
#include <thread>
#include <condition_variable>
#include <vector>
#include <algorithm>
#include "../board/board.cpp"
#include "../movegeneration/movegen.cpp"
#include "lookup.cpp"
#include "../board/game.cpp"
#include "../board/zobrist/transpositiontable.cpp"
#include "see.cpp"
using namespace std;

const bool LOG = false;

struct Evaluation {
    int score;
    u32 bestMove;

    Evaluation(int score, u32 bestMove) : score(score), bestMove(bestMove) {}
    Evaluation() : score(NO_EVAL), bestMove(NO_MOVE) {}

    Evaluation operator-() {
        score = -score;
        return *this;
    }
};

struct EvaluationContext {
    u64 attacked[7];
    u64 doubleAttacked;
    int kingAttackers;
    int kingAttackersWeight;
    u64 kingRing;
    u64 pawnsSee;
    u16 kingSquare;
};

template<bool isWhite>
int winEval(const Board &board) {
    // TODO: add more winning endgames
    if constexpr (isWhite) {
        if (board.BPawn) return 0;
        if (board.WQueen) return 1000;
        if (board.WRook) return 1000;
        return 0;
    } else {
        if (board.WPawn) return 0;
        if (board.BQueen) return 1000;
        if (board.BRook) return 1000;
        return 0;
    }
}

const int kingAttackersWeights[7] = {0, 0, 20, 20, 40, 80, 0};
const int kingAttackTable[9] = {0, 0, 50, 75, 88, 94, 97, 99, 99};

// BONUS
const S PASSED_PAWN_BONUS[8] = {S(0), S(10), S(20, 25), S(40, 45), S(60, 70), S(90, 100), S(100, 130), S(0)};
const S PASSED_STOP_CONTROL[8] = {S(0), S(5), S(5), S(10), S(20), S(50), S(300), S(0)};
const S KNIGHT_MOBILITY = S(2);
const S BISHOP_MOBILITY = S(3, 2);
const S QUEEN_MOBILITY = S(1);
const S ROOK_MOBILITY_FILE = S(3, 2);
const S ROOK_MOBILITY_RANK = S(2);
const S ROOK_ON_SOPEN_FILE = S(5, 2);
const S ROOK_ON_OPEN_FILE = S(10, 2);
const S CONNECTED_ROOKS = S(10);
const S ROOK_BEHIND_PASSED = S(10, 20);
const S KING_PAWN_SHIELD = S(15, 3);
const S DEFENDED_PAWN = S(5, 10);
const S PAWN_DEFENDED_PIECE = S(5);
const S BISHOP_PAIR = S(10, 20);

// PENALTIES
const S OPEN_FILES_AROUND_KING[] = {0, S(-20, -5), S(-45, -10), S(-100, -15)};
const S ISOLATED_PAWN = S(-15, -10);
const S DOUBLED_PAWN = S(-10, -30);
const S KING_WEAK_SQUARE = S(-25, -15);
const S KNIGHT_PAIR = S(-10, -20);

template <bool isWhite>
S evalKnight(Board &board, const u16 &square, EvaluationContext &friendly, EvaluationContext &enemy) {
    u64 attacks = M42::knight_attacks(square);
    friendly.attacked[KNIGHT] |= attacks;
    friendly.doubleAttacked |= friendly.attacked[0] & attacks;
    friendly.attacked[0] |= attacks;
    int moves = countSetBits(attacks);
    if (attacks & enemy.kingRing) {
        // Count multiple occ: countSetBits?
        enemy.kingAttackers++;
        enemy.kingAttackersWeight += kingAttackersWeights[KNIGHT];
    }
    S score = isWhite ? Lookup::whiteKnightValue(square) : Lookup::blackKnightValue(square);
    if constexpr (LOG) {
        cout << "Eval Knight at " << toAlgebraic(square) << ":" << endl;
        cout << " - PIECE SQUARE TABLE: " << score << endl;
        cout << " - MOBILITY SCORE: " << KNIGHT_MOBILITY * moves << endl;
    }
    if (SQUARE_BB[square] & friendly.pawnsSee) {
        score += PAWN_DEFENDED_PIECE;
        if constexpr (LOG) {
            cout << " - DEFENDED BY PAWN: " << PAWN_DEFENDED_PIECE << endl;
        }
    }
    return KNIGHT_MOBILITY * moves + score;
}

template <bool isWhite>
S evalBishop(Board &board, const u16 &square, EvaluationContext &friendly, EvaluationContext &enemy) {
    u64 attacks = M42::bishop_attacks(square, board.Occupied ^ (isWhite ? board.WQueen : board.BQueen));
    friendly.attacked[BISHOP] |= attacks;
    friendly.doubleAttacked |= friendly.attacked[0] & attacks;
    friendly.attacked[0] |= attacks;
    int moves = countSetBits(attacks);
    if (attacks & enemy.kingRing) {
        // Count multiple occ: countSetBits?
        enemy.kingAttackers++;
        enemy.kingAttackersWeight += kingAttackersWeights[KNIGHT];
    }
    S score = isWhite ? Lookup::whiteBishopValue(square) : Lookup::blackBishopValue(square);
    if constexpr (LOG) {
        cout << "Eval Bishop at " << toAlgebraic(square) << ":" << endl;
        cout << " - PIECE SQUARE TABLE: " << score << endl;
        cout << " - MOBILITY SCORE: " << BISHOP_MOBILITY * moves << endl;
    }
    if (SQUARE_BB[square] & friendly.pawnsSee) {
        score += PAWN_DEFENDED_PIECE;
        if constexpr (LOG) {
            cout << " - DEFENDED BY PAWN: " << PAWN_DEFENDED_PIECE << endl;
        }
    }
    return BISHOP_MOBILITY * moves + score;
}

template <bool isWhite>
S evalRook(Board &board, const u16 &square, EvaluationContext &friendly, EvaluationContext &enemy) {
    u64 takeOut = isWhite ? board.WQueen | board.WRook : board.BQueen | board.BRook;
    u64 attacks = M42::rook_attacks(square, board.Occupied ^ takeOut);
    friendly.attacked[ROOK] |= attacks;
    friendly.doubleAttacked |= friendly.attacked[0] & attacks;
    friendly.attacked[0] |= attacks;
    int file = square % 8;
    int filemoves = countSetBits(attacks & FILES[file]);
    int rankmoves = countSetBits(attacks & RANKS[square / 8]);
    S score = ROOK_MOBILITY_FILE * filemoves;
    score += ROOK_MOBILITY_RANK * rankmoves;
    if constexpr (LOG) {
        cout << "Eval Rook at " << toAlgebraic(square) << ":" << endl;
        cout << " - MOBILITY SCORE: " << score << endl;
        cout << " - PIECE SQUARE TABLE: " << (isWhite ? Lookup::whiteRookValue(square) : Lookup::blackRookValue(square)) << endl;
    }
    score += isWhite ? Lookup::whiteRookValue(square) : Lookup::blackRookValue(square);
    if (attacks & board.getFriendly<isWhite>(ROOK)) {
        score += CONNECTED_ROOKS;
        if constexpr (LOG) {
            cout << " - CONNECTED ROOKS BONUS: " << CONNECTED_ROOKS << endl;
        }
    }
    if (attacks & enemy.kingRing) {
        enemy.kingAttackers++;
        enemy.kingAttackersWeight += kingAttackersWeights[KNIGHT];
    }

    bool isOnSemiOpenFile = (board.getFriendly<isWhite>(PAWN) & FILES[file]) == 0;
    if (isOnSemiOpenFile) {
        bool isOnOpenFile = ((board.WPawn | board.BPawn) & FILES[file]) == 0;
        if (isOnOpenFile) score += ROOK_ON_OPEN_FILE;
        else score += ROOK_ON_SOPEN_FILE;
        if constexpr (LOG) {
            if (isOnOpenFile) cout << " - OPEN FILE BONUS: " << ROOK_ON_OPEN_FILE << endl;
            else cout << " - SEMI OPEN FILE BONUS: " << ROOK_ON_SOPEN_FILE << endl;
        }
    }
    return score;
}

template <bool isWhite>
S evalQueen(Board &board, const u16 &square, EvaluationContext &friendly, EvaluationContext &enemy) {
    u64 attacks = M42::bishop_attacks(square, board.Occupied ^ (isWhite ? board.WBishop : board.BBishop));
    attacks |= M42::rook_attacks(square, board.Occupied ^ (isWhite ? board.WRook : board.BRook));
    friendly.attacked[QUEEN] |= attacks;
    friendly.doubleAttacked |= friendly.attacked[0] & attacks;
    friendly.attacked[0] |= attacks;
    int moves = countSetBits(M42::queen_attacks(square, board.Occupied));
    if (attacks & enemy.kingRing) {
        enemy.kingAttackers++;
        enemy.kingAttackersWeight += kingAttackersWeights[KNIGHT];
    }
    S pieceSqTable = isWhite ? Lookup::whiteQueenValue(square) : Lookup::blackQueenValue(square);
    if constexpr (LOG) {
        cout << "Eval Queen at " << toAlgebraic(square) << ":" << endl;
        cout << " - PIECE SQUARE TABLE: " << pieceSqTable << endl;
        cout << " - MOBILITY SCORE: " << QUEEN_MOBILITY * moves << endl;
    }
    return QUEEN_MOBILITY * moves + pieceSqTable;
}

template <bool isWhite>
S passedPawnEval(Game &game, const u16 &square) {
    if constexpr (LOG) {
        cout << " - PASSED PAWN: " << endl;
    }
    int pawnRank = square / 8;
    int i = isWhite ? pawnRank : 7 - square / 8;
    S score = PASSED_PAWN_BONUS[i];
    if constexpr (LOG) {
        cout << "   - BONUS: " << score << endl;
    }
    u64 defendingRooks = game.board.getFriendly<isWhite>(ROOK) & M42::rook_attacks(square, game.board.Occupied);
    while (defendingRooks) {
        int rookSquare = pop_LSB(defendingRooks);
        int rookRank = rookSquare / 8;
        if (isWhite) {
            if (rookRank < pawnRank) {
                score += ROOK_BEHIND_PASSED;
                if constexpr (LOG) {
                    cout << "   - ROOK BEHIND: " << ROOK_BEHIND_PASSED << endl;
                }
            }
        } else {
            if (rookRank > pawnRank) {
                score += ROOK_BEHIND_PASSED;
                if constexpr (LOG) {
                    cout << "   - ROOK BEHIND: " << ROOK_BEHIND_PASSED << endl;
                }
            }
        }
    }
    u64 frontSquares = Lookup::frontSquares<isWhite>(square);
    u16 stopSquare = isWhite ? square + 8 : square - 8;
    u64 teleStopSquares = frontSquares ^ SQUARE_BB[stopSquare];
    // Check the control over the front squares



    // SEE pawn advance if not stopped (if turn to move)
    // if (!game.board.Occupied & SQUARE_BB[stopSquare]) {
    //     int see = SEE::moveSee(game, Move::Move(square, stopSquare, PAWN, NO_PIECE, NO_PIECE, false, false, false));
    //     if (see >= 0) {
    //         score += (isWhite == game.whiteToMove) ? PASSED_STOP_CONTROL[i] : PASSED_STOP_CONTROL[i - 1];
    //         if constexpr (LOG) {
    //             cout << "   - STOP CONTROL: " << ((isWhite == game.whiteToMove) ? PASSED_STOP_CONTROL[i] : PASSED_STOP_CONTROL[i - 1]) << endl;
    //         }
    //     }
    // }
    // TODO: control of other front squares
        // Control of stop square (crashes engine??)
        // int see = SEE::squareSee(game, stopSquare);
        // if (see < 0) {
        //     score -= PASSED_STOP_CONTROL[i] / 2;
        // }
    // TODO: square rule if only enemy king defender
    // TODO: Scale to enemy pieces
    return score;
}

template <bool isWhite>
S evalPawn(Game& game, const u16 &square, EvaluationContext &friendly, EvaluationContext &enemy) {
    S score = S(0);
    // Pawn structure
    bool isPassed = Lookup::isPassedPawn<isWhite>(square, game.board.getEnemy<isWhite>(PAWN));
    bool isIsolated = Lookup::isIsolatedPawn(square, game.board.getFriendly<isWhite>(PAWN));
    bool isDoubled = Lookup::isDoubledPawn<isWhite>(square, game.board.getFriendly<isWhite>(PAWN));
    bool isDefended = get_bit(friendly.pawnsSee, square);
    bool isSideBySide = get_bit(friendly.pawnsSee, square + (isWhite ? 8 : -8));
    score += isWhite ? Lookup::whitePawnValue(square) : Lookup::blackPawnValue(square);
    if constexpr (LOG) {
        cout << "Eval Pawn at " << toAlgebraic(square) << ":" << endl;
        cout << " - PIECE SQUARE TABLE: " << (isWhite ? Lookup::whitePawnValue(square) : Lookup::blackPawnValue(square)) << endl;
    }
    if (isIsolated) {
        score += ISOLATED_PAWN;
        if constexpr (LOG) {
            cout << " - ISOLATED PAWN: " << ISOLATED_PAWN << endl;
        }
    }
    if (isDoubled) {
        score += DOUBLED_PAWN;
        if constexpr (LOG) {
            cout << " - DOUBLED PAWN: " << DOUBLED_PAWN << endl;
        }
    }
    if (isDefended || isSideBySide) {
        score += DEFENDED_PAWN; // defended or side by side?
        if constexpr (LOG) {
            cout << " - DEFENDED OR SIDE PAWN: " << DEFENDED_PAWN << endl;
        }
    }
    if (isPassed) {
        score += passedPawnEval<isWhite>(game, square);
    }

    return score;
}

template <bool isWhite>
S evalKingSafety(const Board &board, EvaluationContext &friendly, EvaluationContext &enemy) {
    S score = isWhite ? Lookup::whiteKingValue(friendly.kingSquare) : Lookup::blackKingValue(friendly.kingSquare);
    u64 weak =
        enemy.attacked[0]
        & ~friendly.doubleAttacked
        & (friendly.attacked[QUEEN] | friendly.attacked[KING] | ~friendly.attacked[0]);

    score += KING_WEAK_SQUARE * countSetBits(weak & friendly.attacked[KING]);
    if constexpr (LOG) {
        cout << "Eval King at " << toAlgebraic(friendly.kingSquare) << ":" << endl;
        cout << " - PIECE SQUARE TABLE: " << (isWhite ? Lookup::whiteKingValue(friendly.kingSquare) : Lookup::blackKingValue(friendly.kingSquare)) << endl;
        cout << " - WEAK SQUARES: " << (KING_WEAK_SQUARE * countSetBits(weak & friendly.attacked[KING])) << endl;
        cout << " - KING ATTACKERS: " << enemy.kingAttackersWeight * kingAttackTable[enemy.kingAttackers] / 100 << endl;
    }

    score += enemy.kingAttackersWeight * kingAttackTable[enemy.kingAttackers] / 100;

    // Pawn shield, open files
    if (isWhite && friendly.kingSquare < 16) {
        score += KING_PAWN_SHIELD * Lookup::pawnsShield<true>(friendly.kingSquare, board.WPawn);
        score += OPEN_FILES_AROUND_KING[Lookup::openFilesAround(friendly.kingSquare, board.WPawn)];
        if constexpr (LOG) {
            cout << " - PAWN SHIELD: " << KING_PAWN_SHIELD * Lookup::pawnsShield<true>(friendly.kingSquare, board.WPawn) << endl;
            cout << " - OPEN FILES AROUND KING: " << OPEN_FILES_AROUND_KING[Lookup::openFilesAround(friendly.kingSquare, board.WPawn)] << endl;
        }
    } else if (!isWhite && friendly.kingSquare > 47) {
        score += KING_PAWN_SHIELD * Lookup::pawnsShield<false>(friendly.kingSquare, board.BPawn);
        score += OPEN_FILES_AROUND_KING[Lookup::openFilesAround(friendly.kingSquare, board.BPawn)];
        if constexpr (LOG) {
            cout << " - PAWN SHIELD: " << KING_PAWN_SHIELD * Lookup::pawnsShield<false>(friendly.kingSquare, board.BPawn) << endl;
            cout << " - OPEN FILES AROUND KING: " << OPEN_FILES_AROUND_KING[Lookup::openFilesAround(friendly.kingSquare, board.BPawn)] << endl;
        }
    }

    return score;
}

EvaluationContext white;
EvaluationContext black;

int staticEvaluation(Game &g) {
    auto tt = Transposition::evalTable.getEntry(g.zobristHash);
    if (tt != nullptr) return tt->score;

    white.pawnsSee = pawnSees(true, g.board.WPawn);
    black.pawnsSee = pawnSees(false, g.board.BPawn);
    white.kingAttackersWeight = 0;
    black.kingAttackersWeight = 0;
    white.kingAttackers = 0;
    black.kingAttackers = 0;
    white.kingSquare = get_LSB(g.board.WKing);
    black.kingSquare = get_LSB(g.board.BKing);
    white.kingRing = Lookup::kingRing<true>(white.kingSquare);
    black.kingRing = Lookup::kingRing<false>(black.kingSquare);
    white.attacked[0] = white.pawnsSee; white.attacked[1] = white.pawnsSee; white.attacked[2] = 0;
    white.attacked[3] = 0; white.attacked[4] = 0; white.attacked[5] = 0; white.attacked[6] = 0;
    black.attacked[0] = black.pawnsSee; black.attacked[1] = black.pawnsSee; black.attacked[2] = 0;
    black.attacked[3] = 0; black.attacked[4] = 0; black.attacked[5] = 0; black.attacked[6] = 0;
    white.doubleAttacked = 0;
    black.doubleAttacked = 0;

    S whiteScore = S(0);
    S blackScore = S(0);

    u64 wKnight = g.board.WKnight;
    if (countSetBits(wKnight) > 1) {
        whiteScore += KNIGHT_PAIR;
        if constexpr (LOG) {
            cout << "--- WHITE KNIGHT PAIR: " << KNIGHT_PAIR << endl;
        }
    }
    while (wKnight) {
        int square = pop_LSB(wKnight);
        whiteScore += evalKnight<true>(g.board, square, white, black);
    }
    u64 wBishop = g.board.WBishop;
    if (countSetBits(wBishop) > 1) {
        whiteScore += BISHOP_PAIR;
        if constexpr (LOG) {
            cout << "--- WHITE BISHOP PAIR: " << BISHOP_PAIR << endl;
        }
    }
    while (wBishop) {
        int square = pop_LSB(wBishop);
        whiteScore += evalBishop<true>(g.board, square, white, black);
    }
    u64 wRook = g.board.WRook;
    while (wRook) {
        int square = pop_LSB(wRook);
        whiteScore += evalRook<true>(g.board, square, white, black);
    }
    u64 wQueen = g.board.WQueen;
    while (wQueen) {
        int square = pop_LSB(wQueen);
        whiteScore += evalQueen<true>(g.board, square, white, black);
    }

    if (whiteScore.opening < 200) {
        blackScore += winEval<false>(g.board);
        if constexpr (LOG) {
            cout << "--- BLACK WIN EVAL: " << winEval<false>(g.board) << endl;
        }
    }

    u64 bKnight = g.board.BKnight;
    if (countSetBits(bKnight) > 1) {
        blackScore += KNIGHT_PAIR;
        if constexpr (LOG) {
            cout << "--- BLACK KNIGHT PAIR: " << KNIGHT_PAIR << endl;
        }
    }
    while (bKnight) {
        int square = pop_LSB(bKnight);
        blackScore += evalKnight<false>(g.board, square, black, white);
    }
    u64 bBishop = g.board.BBishop;
    if (countSetBits(bBishop) > 1) {
        blackScore += BISHOP_PAIR;
        if constexpr (LOG) {
            cout << "--- BLACK BISHOP PAIR: " << BISHOP_PAIR << endl;
        }
    }
    while (bBishop) {
        int square = pop_LSB(bBishop);
        blackScore += evalBishop<false>(g.board, square, black, white);
    }
    u64 bRook = g.board.BRook;
    while (bRook) {
        int square = pop_LSB(bRook);
        blackScore += evalRook<false>(g.board, square, black, white);
    }
    u64 bQueen = g.board.BQueen;
    while (bQueen) {
        int square = pop_LSB(bQueen);
        blackScore += evalQueen<false>(g.board, square, black, white);
    }

    if (blackScore.opening < 200) {
        whiteScore += winEval<true>(g.board);
        if constexpr (LOG) {
            cout << "--- WHITE WIN EVAL: " << winEval<true>(g.board) << endl;
        }
    }

    white.attacked[KING] = M42::king_attacks(white.kingSquare);
    white.doubleAttacked |= white.attacked[0] & white.attacked[KING];
    black.attacked[KING] = M42::king_attacks(black.kingSquare);
    black.doubleAttacked |= black.attacked[0] & black.attacked[KING];

    u64 wPawn = g.board.WPawn;
    u64 bPawn = g.board.BPawn;
    u64 pawns = wPawn | bPawn;

    while (wPawn) {
        int square = pop_LSB(wPawn);
        whiteScore += evalPawn<true>(g, square, white, black);
    }
    while (bPawn) {
        int square = pop_LSB(bPawn);
        blackScore += evalPawn<false>(g, square, black, white);
    }

    whiteScore += evalKingSafety<true>(g.board, white, black);
    blackScore += evalKingSafety<false>(g.board, black, white);

    // Tempo
    if (g.whiteToMove) whiteScore += S(10);
    else blackScore += S(10);
    if constexpr (LOG) {
        cout << "--- TEMPO: " << S(10) << endl;
    }

    S s = (whiteScore) - (blackScore);
    int score = g.whiteToMove ? s.score(g.phase) : -s.score(g.phase);
    Transposition::evalTable.updateEntry(g.zobristHash, score);
    return score;
}
