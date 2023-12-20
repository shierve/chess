#pragma once
#include "../../utils/utils.cpp"
#include "../game.cpp"
#include "evalTransposition.cpp"
#include <algorithm>
#include <unordered_map>
#include <list>

// 24 bytes per entry
struct TranspositionEntry {
    u64 zobristKey;
    int score;
    int depth;
    u32 bestMove;
    bool exact;
    bool upperBound;
};

class TranspositionTable {
    private:
        static const size_t maxSize = 20000000; // 24bytes * 20M = 480MB
        std::unordered_map<uint64_t, std::list<TranspositionEntry>::iterator> table;
        std::list<TranspositionEntry> entryList;
    public:
        void updateEntry(const u64 &zobristKey, const int &score, const int &depth, const u32 &bestMove, bool exact, bool upperBound = false) {
            auto it = table.find(zobristKey);

            if (it != table.end()) {
                if (it->second->depth < depth || (it->second->depth == depth && it->second->exact == false)) {
                    it->second->score = score;
                    it->second->depth = depth;
                    it->second->bestMove = bestMove;
                    it->second->exact = exact;
                    it->second->upperBound = upperBound;
                };
                entryList.splice(entryList.begin(), entryList, it->second);
            } else {
                if (table.size() >= maxSize) {
                    // clear 5% of the table
                    // cout << "clearing table" << endl;
                    // for (int i = 0; i < maxSize * 0.05; i++) {
                    auto last = entryList.end();
                    --last;
                    table.erase(last->zobristKey);
                    entryList.pop_back();
                    // }
                    // table.clear();
                    // cout << "table cleared" << endl;
                }

                entryList.push_front({zobristKey, score, depth, bestMove, exact, upperBound});
                table[zobristKey] = entryList.begin();
            }
        }

        const TranspositionEntry* getEntry(const u64 &zobristKey) const {
            auto it = table.find(zobristKey);
            return (it != table.end()) ? &(*(it->second)) : nullptr;
        }

        void clear() {
            table.clear();
            entryList.clear();
        }
};

namespace Transposition {
    TranspositionTable table;
    EvalTable evalTable;

    // Gets the best moves by checking the transposition table
    vector<u32> bestMoves(Game game) {
        vector<u32> moves;
        bool finished = false;
        vector<u64> visited;
        while (true) {
            visited.push_back(game.zobristHash);
            auto transpositionEntry = table.getEntry(game.zobristHash);
            if (transpositionEntry == nullptr) {
                cout << "Entry not found in transposition table." << endl;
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
