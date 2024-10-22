#pragma once
#include "../../utils/utils.cpp"
#include "../game.cpp"
#include <algorithm>
#include <unordered_map>
#include <list>

const int SIZE = 1 << 25;
const int MASK = SIZE - 1;

struct TranspositionEntry {
    u64 zobristKey;
    int score;
    int depth;
    u32 bestMove;
    bool exact;
    bool upperBound;

    TranspositionEntry(const u64 &zobristKey, const int &score, const int &depth, const u32 &bestMove, bool exact, bool upperBound = false) : zobristKey(zobristKey), score(score), depth(depth), bestMove(bestMove), exact(exact), upperBound(upperBound) {}
    TranspositionEntry() : zobristKey(0), score(NO_EVAL), depth(0), bestMove(NO_MOVE), exact(false), upperBound(false) {}
};

class TranspositionTable {
    private:
        TranspositionEntry entries[SIZE];

        int index(const u64 &zobristKey) const {
            return zobristKey & MASK;
        }
    public:
        TranspositionTable() {
            clear();
        }

        void updateEntry(const u64 &zobristKey, const int &score, const int &depth, const u32 &bestMove, bool exact, bool upperBound = false) {
            int i = index(zobristKey);
            TranspositionEntry* entry = &entries[i];

            if ((*entry).zobristKey == 0) {
                (*entry).zobristKey = zobristKey;
                (*entry).score = score;
                (*entry).depth = depth;
                (*entry).bestMove = bestMove;
                (*entry).exact = exact;
                (*entry).upperBound = upperBound;
            } else if ((*entry).depth < depth || ((*entry).depth == depth && (*entry).exact == false)) {
                (*entry).zobristKey = zobristKey;
                (*entry).score = score;
                (*entry).depth = depth;
                (*entry).bestMove = bestMove;
                (*entry).exact = exact;
                (*entry).upperBound = upperBound;
            }
        }

        const TranspositionEntry* getEntry(const u64 &zobristKey) const {
            int i = index(zobristKey);
            auto entry = &entries[i];
            return (*entry).zobristKey == zobristKey ? entry : nullptr;
        }

        void clear() {
            for (int i = 0; i < SIZE; i++) {
                entries[i] = TranspositionEntry();
            }
        }
};

struct EvalEntry {
    u64 zobristKey;
    int score;

    EvalEntry(const u64 &zobristKey, const int &score) : zobristKey(zobristKey), score(score) {}
    EvalEntry() : zobristKey(0), score(NO_EVAL) {}
};

class EvalTable {
    private:
        EvalEntry entries[SIZE];

        int index(const u64 &zobristKey) const {
            return zobristKey & MASK;
        }
    public:
        EvalTable() {
            clear();
        }

        void updateEntry(const u64 &zobristKey, const int &score) {
            int i = index(zobristKey);
            EvalEntry* entry = &entries[i];
            (*entry).zobristKey = zobristKey;
            (*entry).score = score;
        }

        const EvalEntry* getEntry(const u64 &zobristKey) const {
            int i = index(zobristKey);
            auto entry = &entries[i];
            return (*entry).zobristKey == zobristKey ? entry : nullptr;
        }

        void clear() {
            for (int i = 0; i < SIZE; i++) {
                entries[i] = EvalEntry();
            }
        }
};

struct TranspositionLookup {
    int score;
    u32 bestMove;

    TranspositionLookup(const int &score, const u32 &bestMove) : score(score), bestMove(bestMove) {}
};

namespace Transposition {
    TranspositionTable table;
    EvalTable evalTable;

    TranspositionLookup lookup(const u64 &zobristKey, const int &depth, const int &alpha, const int &beta) {
        auto transpositionEntry = Transposition::table.getEntry(zobristKey);
        if (transpositionEntry != nullptr) {
            if (transpositionEntry->depth >= depth) {
                if (transpositionEntry->exact) {
                    return TranspositionLookup(transpositionEntry->score, transpositionEntry->bestMove);
                } else if (transpositionEntry->upperBound && transpositionEntry->score <= alpha) {
                    return TranspositionLookup(alpha, transpositionEntry->bestMove);
                } else if (!transpositionEntry->upperBound && transpositionEntry->score >= beta) {
                    return TranspositionLookup(beta, transpositionEntry->bestMove);
                }
            }
            return TranspositionLookup(NO_EVAL, transpositionEntry->bestMove);
        }
        return TranspositionLookup(NO_EVAL, NO_MOVE);
    }

    // Gets the best moves by checking the transposition table
    vector<u32> bestMoves(Game game) {
        vector<u32> moves;
        bool finished = false;
        vector<u64> visited;
        while (true) {
            visited.push_back(game.zobristHash);
            auto transpositionEntry = table.getEntry(game.zobristHash);
            if (transpositionEntry == nullptr) {
                // cout << "Entry not found in transposition table." << endl;
                break;
            }
            if (transpositionEntry->bestMove == NO_MOVE || transpositionEntry->depth <= 0) {
                break;
            } else {
                moves.push_back(transpositionEntry->bestMove);
                game.makeMove(transpositionEntry->bestMove);
                // detect loop
                if (find(visited.begin(), visited.end(), game.zobristHash) != visited.end()) {
                    break;
                }
            }
        }
        return moves;
    }
}
