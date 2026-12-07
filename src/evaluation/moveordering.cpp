#include "../utils/utils.cpp"
#include "../board/game.cpp"
#include "../movegeneration/movegen.cpp"
#include "../utils/print.cpp"
#include "see.cpp"
#include "lookup.cpp"

const int MAX_DEPTH = 64;
u32 killerMoves[MAX_DEPTH + 1][2] = {0}; // [depth][move1, move2], depth goes up to MAX_DEPTH
int history[2][7][64] = {0}; // [color][piece][square]

void killerMove(const u32 &move, const int &depth, const int &color) {
    if (Move::pieceCaptured(move)) return;
    // Keep the two most recent killers
    if (killerMoves[depth][0] != move) {
        killerMoves[depth][1] = killerMoves[depth][0];
        killerMoves[depth][0] = move;
    }
    history[color][Move::pieceMoved(move)][Move::to(move)] += depth * depth;
}

bool isKillerMove(const u32 &move, int depth) {
    if (killerMoves[depth][0] == move) return true;
    if (killerMoves[depth][1] == move) return true;
    return false;
}

// Quicksort
int partition(vector<u32> &moves, vector<int> &ratings, int low, int high) {
    int pivot = ratings[high];
    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (ratings[j] > pivot) {
            i++;
            swap(ratings[i], ratings[j]);
            swap(moves[i], moves[j]);
        }
    }
    swap(ratings[i + 1], ratings[high]);
    swap(moves[i + 1], moves[high]);
    return i + 1;
}
void quicksort(vector<u32> &moves, vector<int> &ratings, int low, int high) {
    if (low < high) {
        int pivot = partition(moves, ratings, low, high);
        quicksort(moves, ratings, low, pivot - 1);
        quicksort(moves, ratings, pivot + 1, high);
    }
}
// Quicksort with SEE values
int partition(vector<u32> &moves, vector<int> &ratings, int low, int high, vector<int> &seeValues) {
    int pivot = ratings[high];
    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (ratings[j] > pivot) {
            i++;
            swap(ratings[i], ratings[j]);
            swap(moves[i], moves[j]);
            swap(seeValues[i], seeValues[j]);
        }
    }
    swap(ratings[i + 1], ratings[high]);
    swap(moves[i + 1], moves[high]);
    swap(seeValues[i + 1], seeValues[high]);
    return i + 1;
}
void quicksort(vector<u32> &moves, vector<int> &ratings, int low, int high, vector<int> &seeValues) {
    if (low < high) {
        int pivot = partition(moves, ratings, low, high, seeValues);
        quicksort(moves, ratings, low, pivot - 1, seeValues);
        quicksort(moves, ratings, pivot + 1, high, seeValues);
    }
}

// Move ordering
const int BEST_MOVE = 100000;
const int PROMOTED_QUEEN = 10000;
const int WINNING_CAPTURE = 2000;
const int LOSING_CAPTURE = 100;
const int KILLER_MOVE = 2000;
const int LAST_SQUARE_CAPTURE = 500;
const int CASTLE = 500;
const int SAFE_CHECK = 500;
const int BASE_MOVE = 50;

vector<int> orderMoves(vector<u32> &moves, Game &game, const int depth, const u16 &lastSquare = NO_SQUARE, const u32 &bestMove = NO_MOVE) {
    vector<int> ratings;
    vector<int> seeValues;
    u64 enemyPawnSees = pawnSees(game.whiteToMove, game.whiteToMove ? game.board.BPawn : game.board.WPawn);
    u64 enemySees = game.whiteToMove ?
        seesNoPawn(game.board.BKnight, game.board.BBishop, game.board.BRook, game.board.BQueen, game.board.BKing, game.board.Occupied) :
        seesNoPawn(game.board.WKnight, game.board.WBishop, game.board.WRook, game.board.WQueen, game.board.WKing, game.board.Occupied);

    // Assign scores to moves
    for (auto move : moves) {
        int rating = 0;
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        bool safe = !(SQUARE_BB[to] & (enemyPawnSees | enemySees));
        int pieceMoved = Move::pieceMoved(move);
        int pieceCaptured = Move::pieceCaptured(move);
        if (move == bestMove) {
            ratings.push_back(BEST_MOVE);
            seeValues.push_back(0);
            continue;
        }
        int see = 0;
        if (pieceCaptured != NO_PIECE) {
            see = SEE::captureSee(game, move);

            if (see < 0) {
                rating += LOSING_CAPTURE + see;
            } else {
                rating += WINNING_CAPTURE + see;
            }
            if (to == lastSquare) {
                rating += LAST_SQUARE_CAPTURE;
            }
        } else {
            if (depth > 0 && isKillerMove(move, depth)) {
                rating += KILLER_MOVE;
            }
            rating += min(history[game.whiteToMove ? 1 : 0][pieceMoved][to], 1000);
            if (SQUARE_BB[to] & enemyPawnSees) {
                rating -= basePieceValue[pieceMoved].opening;
            } else if (SQUARE_BB[to] & enemySees) {
                rating -= basePieceValue[pieceMoved].opening / 4;
            }
        }
        if (pieceMoved == PAWN) {
            if (Move::promotedTo(move) == QUEEN) {
                rating += PROMOTED_QUEEN;
            }
        }
        if (pieceMoved == KING) {
            if (abs(to - from) == 2) {
                rating += CASTLE;
            }
        } else {
            S fromScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, from);
            S toScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, to);

            rating += BASE_MOVE + toScore.opening - fromScore.opening;
        }
        if (Move::isCheck(move)) {
            if (safe || see > 0) {
                // Safe and winning checks
                rating += SAFE_CHECK;
            }
        }
        ratings.push_back(rating);
        seeValues.push_back(see);
    }
    quicksort(moves, ratings, 0, moves.size() - 1, seeValues);
    return seeValues;
}

vector<int> orderCaptures(vector<u32> &moves, Game &game, const u16 &lastSquare, const u32 &bestMove = NO_MOVE) {
    vector<int> ratings;
    vector<int> seeValues;
    u64 enemyPawnSees = pawnSees(game.whiteToMove, game.whiteToMove ? game.board.BPawn : game.board.WPawn);
    u64 enemySees = game.whiteToMove ?
        seesNoPawn(game.board.BKnight, game.board.BBishop, game.board.BRook, game.board.BQueen, game.board.BKing, game.board.Occupied) :
        seesNoPawn(game.board.WKnight, game.board.WBishop, game.board.WRook, game.board.WQueen, game.board.WKing, game.board.Occupied);

    int s = moves.size();
    for (int i = 0; i < s && !moves.empty();) {
        // auto move = moves[i];
        int rating = 0;
        u16 from = Move::from(moves[i]);
        u16 to = Move::to(moves[i]);
        int pieceMoved = Move::pieceMoved(moves[i]);
        int pieceCaptured = Move::pieceCaptured(moves[i]);
        int promotedTo = Move::promotedTo(moves[i]);
        if (moves[i] == bestMove) {
            ratings.push_back(BEST_MOVE);
            seeValues.push_back(0);
            i++;
            continue;
        }
        int see = SEE::captureSee(game, moves[i]);

        // Remove losing captures for Qsearch
        if (see < 0 && !promotedTo) {
            moves.erase(moves.begin() + i);
            s--;
            continue;
        } else {
            rating += WINNING_CAPTURE + see;
        }

        if (to == lastSquare) {
            rating += LAST_SQUARE_CAPTURE;
        }

        if (pieceMoved == PAWN) {
            if (promotedTo == QUEEN) {
                rating += PROMOTED_QUEEN;
            } else if (promotedTo != NO_PIECE) {
                // Only queen promotions are considered in Qsearch
                moves.erase(moves.begin() + i);
                s--;
                continue;
            }
        }
        if (pieceMoved == KING) {
        } else {
            S fromScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, from);
            S toScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, to);
            rating += BASE_MOVE + toScore.opening - fromScore.opening;
        }
        ratings.push_back(rating);
        seeValues.push_back(see);
        i++;
    }
    if (!moves.empty()) {
        quicksort(moves, ratings, 0, moves.size() - 1, seeValues);
    }
    return seeValues;
}