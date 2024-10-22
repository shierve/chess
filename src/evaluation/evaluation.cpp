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

const bool TRACE = false;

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

struct EvalTrace {
    S material, imbalance, pawns, knights, bishops, rooks, queens, mobility, king, kingSafety,
        threats, passedPawns, space, winnable;

    void reset() {
        material = S(0); imbalance = S(0); pawns = S(0); knights = S(0); bishops = S(0);
        rooks = S(0); queens = S(0); mobility = S(0); king = S(0); kingSafety = S(0);
        threats = S(0); passedPawns = S(0); space = S(0); winnable = S(0);
    }
    EvalTrace() : material(S(0)), imbalance(S(0)), pawns(S(0)), knights(S(0)), bishops(S(0)),
        rooks(S(0)), queens(S(0)), mobility(S(0)), king(S(0)), kingSafety(S(0)),
        threats(S(0)), passedPawns(S(0)), space(S(0)), winnable(S(0)) {}
};

void printCompare(EvalTrace w, EvalTrace b) {
    cout << "Material:     " << w.material << " - " << b.material << " = " << w.material - b.material << endl;
    cout << "Imbalance:    " << w.imbalance << " - " << b.imbalance << " = " << w.imbalance - b.imbalance << endl;
    cout << "Pawns:        " << w.pawns << " - " << b.pawns << " = " << w.pawns - b.pawns << endl;
    cout << "Knights:      " << w.knights << " - " << b.knights << " = " << w.knights - b.knights << endl;
    cout << "Bishops:      " << w.bishops << " - " << b.bishops << " = " << w.bishops - b.bishops << endl;
    cout << "Rooks:        " << w.rooks << " - " << b.rooks << " = " << w.rooks - b.rooks << endl;
    cout << "Queens:       " << w.queens << " - " << b.queens << " = " << w.queens - b.queens << endl;
    cout << "Mobility:     " << w.mobility << " - " << b.mobility << " = " << w.mobility - b.mobility << endl;
    cout << "King:         " << w.king << " - " << b.king << " = " << w.king - b.king << endl;
    cout << "King safety:  " << w.kingSafety << " - " << b.kingSafety << " = " << w.kingSafety - b.kingSafety << endl;
    cout << "Threats:      " << w.threats << " - " << b.threats << " = " << w.threats - b.threats << endl;
    cout << "Passed pawns: " << w.passedPawns << " - " << b.passedPawns << " = " << w.passedPawns - b.passedPawns << endl;
    cout << "Space:        " << w.space << " - " << b.space << " = " << w.space - b.space << endl;
    cout << "Winnable:     " << w.winnable << " - " << b.winnable << " = " << w.winnable - b.winnable << endl;
}

EvalTrace whiteTrace;
EvalTrace blackTrace;

struct EvaluationContext {
    u64 attacked[7];
    u64 doubleAttacked;
    int kingAttackCounter;
    u64 kingRing;
    u64 kingAttackArea;
    u64 pawnsSee;
    u16 kingSquare;
};

template<bool isWhite>
int winEval(const Board &board) {
    // TODO: add more winning endgames?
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

// Weight of each piece attacking the king for reference into safetyTable
const int kingAttackerWeights[7] = {0, 0, 2, 2, 3, 5, 0};

// BONUS
const S PASSED_PAWN_BONUS[8] = {S(0), S(3, 10), S(8, 25), S(15, 45), S(40, 70), S(90, 100), S(100, 130), S(0)};
const S PASSED_ADVANCE[8] = {S(0), S(5), S(5), S(10), S(20), S(50), S(300), S(0)}; // Passed pawn can move forward with SEE > 0
const S PASSED_STOP_CONTROL[8] = {S(0), S(5), S(5), S(10), S(20), S(45), S(100), S(0)}; // Passed pawn stop square is controlled
const S ROOK_ON_SOPEN_FILE = S(5, 2); // Semi open file
const S ROOK_ON_OPEN_FILE = S(10, 2); // Open file
const S CONNECTED_ROOKS = S(10); // Rooks see each other
const S ROOK_BEHIND_PASSED = S(10, 20); // Rook behind a passed pawn
const S KING_PAWN_SHIELD = S(15, 3); // Pawn shield in front of king (for each pawn)
const S DEFENDED_PAWN = S(5, 10); // Pawn defended by another pawn
const S PAWN_DEFENDED_PIECE = S(5); // Piece defended by a pawn
const S BISHOP_PAIR = S(10, 20);
const S PAWN_ATTACKED_PIECES[9] = {S(10), S(50), S(100), S(120), S(200), S(300), S(500), S(500), S(500)}; // Pieces attacked by a pawn
// Mobility scores
const S KNIGHT_MOBILITY = S(2);
const S BISHOP_MOBILITY = S(3, 2);
const S QUEEN_MOBILITY = S(1);
const S ROOK_MOBILITY_FILE = S(3, 2);
const S ROOK_MOBILITY_RANK = S(2);

// PENALTIES
const S OPEN_FILES_AROUND_KING[5] = {0, S(-20, -5), S(-45, -10), S(-100, -15), S(-100, -15)}; // The king file counts as 2
const S ISOLATED_PAWN = S(-15, -10);
const S DOUBLED_PAWN = S(-10, -30);
const S KING_WEAK_SQUARE = S(-25, -15); // Weak square around king
const S KNIGHT_PAIR = S(-10, -20);

template <bool isWhite>
S evalKnight(Board &board, const u16 &square, EvaluationContext &friendly, EvaluationContext &enemy) {
    u64 attacks = M42::knight_attacks(square);
    friendly.attacked[KNIGHT] |= attacks;
    friendly.doubleAttacked |= friendly.attacked[0] & attacks;
    friendly.attacked[0] |= attacks;
    int moves = countSetBits(attacks);
    if (attacks & enemy.kingAttackArea) {
        enemy.kingAttackCounter += kingAttackerWeights[KNIGHT] * countSetBits(attacks & enemy.kingAttackArea);
    }
    S score = isWhite ? Lookup::whiteKnightValue(square) : Lookup::blackKnightValue(square);
    
    if (SQUARE_BB[square] & friendly.pawnsSee) score += PAWN_DEFENDED_PIECE;
    if constexpr (TRACE) {
        auto trace = isWhite ? &whiteTrace : &blackTrace;
        trace->material += basePieceValue[KNIGHT];
        trace->knights += score - basePieceValue[KNIGHT];
        trace->mobility += KNIGHT_MOBILITY * moves;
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
    if (attacks & enemy.kingAttackArea) {
        enemy.kingAttackCounter += kingAttackerWeights[KNIGHT]  * countSetBits(attacks & enemy.kingAttackArea);
    }
    S score = isWhite ? Lookup::whiteBishopValue(square) : Lookup::blackBishopValue(square);
    if (SQUARE_BB[square] & friendly.pawnsSee) score += PAWN_DEFENDED_PIECE;
    if constexpr (TRACE) {
        auto trace = isWhite ? &whiteTrace : &blackTrace;
        trace->material += basePieceValue[BISHOP];
        trace->bishops += score - basePieceValue[BISHOP];
        trace->mobility += BISHOP_MOBILITY * moves;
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
    // PSQT
    S score = isWhite ? Lookup::whiteRookValue(square) : Lookup::blackRookValue(square);
    // MOBILITY
    S mobility = ROOK_MOBILITY_FILE * filemoves;
    mobility += ROOK_MOBILITY_RANK * rankmoves;
    // CONNECTED ROOKS
    if (attacks & board.getFriendly<isWhite>(ROOK)) score += CONNECTED_ROOKS;
    // OPEN FILE BONUS
    bool isOnSemiOpenFile = (board.getFriendly<isWhite>(PAWN) & FILES[file]) == 0;
    if (isOnSemiOpenFile) {
        bool isOnOpenFile = (board.getEnemy<isWhite>(PAWN) & FILES[file]) == 0;
        if (isOnOpenFile) score += ROOK_ON_OPEN_FILE;
        else score += ROOK_ON_SOPEN_FILE;
    }
    // KING ATTACKS
    if (attacks & enemy.kingAttackArea) {
        enemy.kingAttackCounter += kingAttackerWeights[ROOK]  * countSetBits(attacks & enemy.kingAttackArea);
    }
    if constexpr (TRACE) {
        auto trace = isWhite ? &whiteTrace : &blackTrace;
        trace->material += basePieceValue[ROOK];
        trace->rooks += score - basePieceValue[ROOK];
        trace->mobility += mobility;
    }
    return score + mobility;
}

template <bool isWhite>
S evalQueen(Board &board, const u16 &square, EvaluationContext &friendly, EvaluationContext &enemy) {
    u64 attacks = M42::bishop_attacks(square, board.Occupied ^ (isWhite ? board.WBishop : board.BBishop));
    attacks |= M42::rook_attacks(square, board.Occupied ^ (isWhite ? board.WRook : board.BRook));
    friendly.attacked[QUEEN] |= attacks;
    friendly.doubleAttacked |= friendly.attacked[0] & attacks;
    friendly.attacked[0] |= attacks;
    int moves = countSetBits(M42::queen_attacks(square, board.Occupied));
    if (attacks & enemy.kingAttackArea) {
        enemy.kingAttackCounter += kingAttackerWeights[QUEEN]  * countSetBits(attacks & enemy.kingAttackArea);
    }
    S pieceSqTable = isWhite ? Lookup::whiteQueenValue(square) : Lookup::blackQueenValue(square);
    if constexpr (TRACE) {
        auto trace = isWhite ? &whiteTrace : &blackTrace;
        trace->material += basePieceValue[QUEEN];
        trace->queens += pieceSqTable - basePieceValue[QUEEN];
        trace->mobility += QUEEN_MOBILITY * moves;
    }
    return QUEEN_MOBILITY * moves + pieceSqTable;
}

template <bool isWhite>
S passedPawnEval(Game &game, const u16 &square) {
    int pawnRank = square / 8;
    int i = isWhite ? pawnRank : 7 - square / 8;
    S score = PASSED_PAWN_BONUS[i];
    // Check for rook behind passed
    u64 defendingRooks = game.board.getFriendly<isWhite>(ROOK) & M42::rook_attacks(square, game.board.Occupied);
    while (defendingRooks) {
        int rookSquare = pop_LSB(defendingRooks);
        int rookRank = rookSquare / 8;
        if (isWhite) {
            if (rookRank < pawnRank) score += ROOK_BEHIND_PASSED;
        } else {
            if (rookRank > pawnRank) score += ROOK_BEHIND_PASSED;
        }
    }

    // Check the control over the front squares and possibility to advance
    u64 frontSquares = Lookup::frontSquares<isWhite>(square);
    u16 stopSquare = isWhite ? square + 8 : square - 8;
    u64 teleStopSquares = frontSquares ^ SQUARE_BB[stopSquare];
    int stopRank = stopSquare / 8;

    // TODO Bonus for defenders of pawn and stop square

    // SEE pawn advance if not stopped (if turn to move)
    if (!(game.board.Occupied & SQUARE_BB[stopSquare])) {
        // Promotion not considered by see
        auto advanceMove = Move::Move(square, stopSquare, PAWN, NO_PIECE, NO_PIECE, false, false, false);
        bool safe = SEE::safeMove(game, advanceMove);
        if (safe) {
            score += (isWhite == game.whiteToMove) ? PASSED_ADVANCE[i] : PASSED_STOP_CONTROL[i];
        }
    } else {
        // Control of stop square if stopped
        bool controlled = SEE::squareControl(isWhite, game, stopSquare);
        if (controlled) {
            score += PASSED_STOP_CONTROL[i];
        }
    }
        
    // TODO square rule if only enemy king defender?
    // TODO Scale to enemy pieces?
    if constexpr (TRACE) {
        auto trace = isWhite ? &whiteTrace : &blackTrace;
        trace->passedPawns += score;
    }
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
    if (isDefended || isSideBySide) score += DEFENDED_PAWN; // defended or side by side?
    if constexpr (TRACE) {
        auto trace = isWhite ? &whiteTrace : &blackTrace;
        trace->material += basePieceValue[PAWN];
        trace->pawns += score - basePieceValue[PAWN];
    }
    if (isPassed) score += passedPawnEval<isWhite>(game, square);

    return score;
}

template <bool isWhite>
S evalKingSafety(const Board &board, EvaluationContext &friendly, EvaluationContext &enemy) {
    S psqt = isWhite ? Lookup::whiteKingValue(friendly.kingSquare) : Lookup::blackKingValue(friendly.kingSquare);
    u64 weak =
        enemy.attacked[0]
        & ~friendly.doubleAttacked
        & (friendly.attacked[QUEEN] | friendly.attacked[KING] | ~friendly.attacked[0]);

    S score = KING_WEAK_SQUARE * countSetBits(weak & friendly.attacked[KING]);

    score -= safetyTable[friendly.kingAttackCounter];

    // Pawn shield, open files
    if (isWhite && friendly.kingSquare < 16) {
        score += KING_PAWN_SHIELD * Lookup::pawnsShield<true>(friendly.kingSquare, board.WPawn);
        score += OPEN_FILES_AROUND_KING[Lookup::openFilesAround(friendly.kingSquare, board.WPawn)];
    } else if (!isWhite && friendly.kingSquare > 47) {
        score += KING_PAWN_SHIELD * Lookup::pawnsShield<false>(friendly.kingSquare, board.BPawn);
        score += OPEN_FILES_AROUND_KING[Lookup::openFilesAround(friendly.kingSquare, board.BPawn)];
    }

    if constexpr (TRACE) {
        auto trace = isWhite ? &whiteTrace : &blackTrace;
        trace->king += psqt;
        trace->kingSafety += score;
    }
    return score + psqt;
}

EvaluationContext white;
EvaluationContext black;

int staticEvaluation(Game &g) {
    auto tt = Transposition::evalTable.getEntry(g.zobristHash);
    if (tt != nullptr) return tt->score;

    if constexpr (TRACE) {
        whiteTrace.reset();
        blackTrace.reset();
    }

    white.pawnsSee = pawnSees(true, g.board.WPawn);
    black.pawnsSee = pawnSees(false, g.board.BPawn);
    white.kingAttackCounter = 0;
    black.kingAttackCounter = 0;
    white.kingSquare = get_LSB(g.board.WKing);
    black.kingSquare = get_LSB(g.board.BKing);
    white.kingRing = Lookup::kingRing<true>(white.kingSquare);
    black.kingRing = Lookup::kingRing<false>(black.kingSquare);
    white.kingAttackArea = M42::king_attacks(white.kingSquare) | SQUARE_BB[white.kingSquare];
    black.kingAttackArea = M42::king_attacks(black.kingSquare) | SQUARE_BB[black.kingSquare];
    white.attacked[0] = white.pawnsSee; white.attacked[1] = white.pawnsSee; white.attacked[2] = 0;
    white.attacked[3] = 0; white.attacked[4] = 0; white.attacked[5] = 0; white.attacked[6] = 0;
    black.attacked[0] = black.pawnsSee; black.attacked[1] = black.pawnsSee; black.attacked[2] = 0;
    black.attacked[3] = 0; black.attacked[4] = 0; black.attacked[5] = 0; black.attacked[6] = 0;
    white.doubleAttacked = 0;
    black.doubleAttacked = 0;

    S whiteScore = S(0);
    S blackScore = S(0);

    // Eval individual pieces (White)
    u64 wKnight = g.board.WKnight;
    if (countSetBits(wKnight) > 1) {
        whiteScore += KNIGHT_PAIR;
        if constexpr (TRACE) {
            whiteTrace.knights += KNIGHT_PAIR;
        }
    }
    while (wKnight) {
        int square = pop_LSB(wKnight);
        whiteScore += evalKnight<true>(g.board, square, white, black);
    }
    u64 wBishop = g.board.WBishop;
    if (countSetBits(wBishop) > 1) {
        whiteScore += BISHOP_PAIR;
        if constexpr (TRACE) {
            whiteTrace.bishops += BISHOP_PAIR;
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
    // Win Eval
    if (whiteScore.opening < 200) {
        blackScore += winEval<false>(g.board);
        if constexpr (TRACE) {
            blackTrace.winnable += winEval<false>(g.board);
        }
    }
    // Eval individual pieces (Black)
    u64 bKnight = g.board.BKnight;
    if (countSetBits(bKnight) > 1) {
        blackScore += KNIGHT_PAIR;
        if constexpr (TRACE) {
            blackTrace.knights += KNIGHT_PAIR;
        }
    }
    while (bKnight) {
        int square = pop_LSB(bKnight);
        blackScore += evalKnight<false>(g.board, square, black, white);
    }
    u64 bBishop = g.board.BBishop;
    if (countSetBits(bBishop) > 1) {
        blackScore += BISHOP_PAIR;
        if constexpr (TRACE) {
            blackTrace.bishops += BISHOP_PAIR;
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
    // Win Eval
    if (blackScore.opening < 200) {
        whiteScore += winEval<true>(g.board);
        if constexpr (TRACE) {
            whiteTrace.winnable += winEval<true>(g.board);
        }
    }

    // Pieces attacked by King
    white.attacked[KING] = M42::king_attacks(white.kingSquare);
    white.doubleAttacked |= white.attacked[0] & white.attacked[KING];
    black.attacked[KING] = M42::king_attacks(black.kingSquare);
    black.doubleAttacked |= black.attacked[0] & black.attacked[KING];

    u64 wPawn = g.board.WPawn;
    u64 bPawn = g.board.BPawn;
    u64 pawns = wPawn | bPawn;

    // Pieces attacked by pawns (Doesn't help?)
    // auto piecesAttackedByWhitePawns = white.pawnsSee & (g.board.Black ^ bPawn);
    // auto piecesAttackedByBlackPawns = black.pawnsSee & (g.board.White ^ wPawn);
    // whiteScore += PAWN_ATTACKED_PIECES[countSetBits(piecesAttackedByWhitePawns)];
    // blackScore += PAWN_ATTACKED_PIECES[countSetBits(piecesAttackedByBlackPawns)];

    // Pawn eval
    while (wPawn) {
        int square = pop_LSB(wPawn);
        whiteScore += evalPawn<true>(g, square, white, black);
    }
    while (bPawn) {
        int square = pop_LSB(bPawn);
        blackScore += evalPawn<false>(g, square, black, white);
    }

    // King safety
    whiteScore += evalKingSafety<true>(g.board, white, black);
    blackScore += evalKingSafety<false>(g.board, black, white);

    if constexpr (TRACE) {
        cout << "---- Eval Trace ----" << endl;
        printCompare(whiteTrace, blackTrace);
        cout << "--------------------" << endl;
    }

    S s = (whiteScore) - (blackScore);
    if constexpr (TRACE) cout << "Eval: " << s << endl;
    int score = g.whiteToMove ? s.score(g.phase) : -s.score(g.phase);
    Transposition::evalTable.updateEntry(g.zobristHash, score);
    return score;
}
