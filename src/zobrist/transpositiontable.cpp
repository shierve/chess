#pragma once
#include "../utils.cpp"
#include <unordered_map>
#include <list>

// 24 bytes per entry
struct TranspositionEntry {
    u64 zobristKey;
    int score;
    int depth;
    u32 bestMove;
};

class TranspositionTable {
    private:
        static const size_t maxSize = 20000000; // 24bytes * 20M = 480MB
        std::unordered_map<uint64_t, std::list<TranspositionEntry>::iterator> table;
        std::list<TranspositionEntry> entryList;
    public:
        void updateEntry(u64 zobristKey, const int &score, const int &depth, const u32 &bestMove) {
            auto it = table.find(zobristKey);

            if (it != table.end()) {
                if (it->second->depth < depth) {
                    it->second->score = score;
                    it->second->depth = depth;
                    it->second->bestMove = bestMove;
                };
                entryList.splice(entryList.begin(), entryList, it->second);
            } else {
                if (table.size() >= maxSize) {
                    // clear 5% of the table
                    // cout << "clearing table" << endl;
                    for (int i = 0; i < maxSize * 0.05; i++) {
                        auto last = entryList.end();
                        --last;
                        table.erase(last->zobristKey);
                        entryList.pop_back();
                    }
                    // table.clear();
                    // cout << "table cleared" << endl;
                }

                entryList.push_front({zobristKey, score, depth, bestMove});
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
}
