#include "../utils/utils.cpp"
#include "../board/game.cpp"
#include "../movegeneration/movegen.cpp"
#include "see.cpp"
#include "lookup.cpp"

bool isKillerMove(const u32 &move, const vector<u32> &killerMoves) {
    if (killerMoves.size() > 0 && killerMoves[0] == move) return true;
    if (killerMoves.size() > 1 && killerMoves[1] == move) return true;
    return false;
}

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

const int WINNING_CAPTURE = 2000;
const int LOSING_CAPTURE = 100;

void orderMoves(vector<u32> &moves, Game &game, const u16 &lastSquare = NO_SQUARE, const u32 &bestMove = NO_MOVE, const vector<u32> &killerMoves = {}) {
    vector<int> ratings;
    u64 enemyPawnSees = pawnSees(game.whiteToMove, game.whiteToMove ? game.board.BPawn : game.board.WPawn);
    u64 enemySees = game.whiteToMove ?
        seesNoPawn(game.board.BKnight, game.board.BBishop, game.board.BRook, game.board.BQueen, game.board.BKing, game.board.Occupied) :
        seesNoPawn(game.board.WKnight, game.board.WBishop, game.board.WRook, game.board.WQueen, game.board.WKing, game.board.Occupied);

    for (auto move : moves) {
        int rating = 0;
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        int pieceMoved = Move::pieceMoved(move);
        int pieceCaptured = Move::pieceCaptured(move);
        if (move == bestMove) {
            ratings.push_back(100000);
            continue;
        }
        if (isKillerMove(move, killerMoves)) {
            rating += 10000;
        }
        if (pieceCaptured != NO_PIECE) {
            int see = SEE::moveSee(game, move);

            if (see < 0) {
                rating += LOSING_CAPTURE + see;
            } else {
                rating += WINNING_CAPTURE + see;
            }
            if (to == lastSquare) {
                rating += 500;
            }
        }
        if (pieceMoved == PAWN) {
            if (Move::promotedTo(move) == QUEEN) {
                rating += 10000;
            }
        } else if (pieceMoved == KING) {
            if (abs(to - from) == 2) {
                rating += 500;
            }
        } else {
            // Take phase into account?
            int fromScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, from).opening;
            int toScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, to).opening;
            rating += toScore - fromScore;

            if (SQUARE_BB[to] & enemyPawnSees) {
                rating -= 100;
            } else if (SQUARE_BB[to] & enemySees) {
                rating -= 25;
            }
            rating += 50;
        }
        if (Move::isCheck(move)) {
            if (!(SQUARE_BB[to] & (enemyPawnSees | enemySees))) { // safe check
                rating += 500;
            } else {
                rating += 100;
            }
        }
        ratings.push_back(rating);
    }
    quicksort(moves, ratings, 0, moves.size() - 1);
}

void orderCaptures(vector<u32> &moves, Game &game, const u16 &lastSquare, const u32 &bestMove = NO_MOVE) {
    vector<int> ratings;
    u64 enemyPawnSees = pawnSees(game.whiteToMove, game.whiteToMove ? game.board.BPawn : game.board.WPawn);
    u64 enemySees = game.whiteToMove ?
        seesNoPawn(game.board.BKnight, game.board.BBishop, game.board.BRook, game.board.BQueen, game.board.BKing, game.board.Occupied) :
        seesNoPawn(game.board.WKnight, game.board.WBishop, game.board.WRook, game.board.WQueen, game.board.WKing, game.board.Occupied);

    int s = moves.size();
    for (int i = 0; i < s; i++) {
        auto move = moves[i];
        int rating = 0;
        u16 from = Move::from(move);
        u16 to = Move::to(move);
        int pieceMoved = Move::pieceMoved(move);
        int pieceCaptured = Move::pieceCaptured(move);
        if (move == bestMove) {
            ratings.push_back(100000);
            continue;
        }
        int see = SEE::moveSee(game, move);

        if (see < 0) {
            moves.erase(moves.begin() + i);
            s--;
            i--;
            continue;
            // rating += LOSING_CAPTURE + see;
        } else {
            rating += WINNING_CAPTURE + see;
        }

        if (to == lastSquare) {
            rating += 1000;
        }

        if (pieceMoved == PAWN) {
            if (Move::promotedTo(move) == QUEEN) {
                rating += 10000;
            }
        } else if (pieceMoved == KING) {
        } else {
            int fromScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, from).opening;
            int toScore = Lookup::pieceValue(game.whiteToMove ? pieceMoved : -pieceMoved, to).opening;
            rating += toScore - fromScore;

            if (SQUARE_BB[to] & enemyPawnSees) {
                rating -= 50;
            } else if (SQUARE_BB[to] & enemySees) {
                rating -= 25;
            }
            rating += 50;
        }
        ratings.push_back(rating);
    }
    if (!moves.empty()) {
        quicksort(moves, ratings, 0, moves.size() - 1);
    }
}