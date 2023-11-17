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
        static const size_t maxSize = 10000000; // 24bytes * 10M = 240MB
        std::unordered_map<uint64_t, std::list<TranspositionEntry>::iterator> table;
        std::list<TranspositionEntry> entryList;
    public:
        void updateEntry(uint64_t zobristKey, int score, int depth, u32 bestMove) {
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
                    auto last = entryList.end();
                    --last;
                    table.erase(last->zobristKey);
                    entryList.pop_back();
                }

                entryList.push_front({zobristKey, score, depth, bestMove});
                table[zobristKey] = entryList.begin();
            }
        }

        const TranspositionEntry* getEntry(uint64_t zobristKey) const {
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
