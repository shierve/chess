#pragma once
#include "../../utils/utils.cpp"
#include "../game.cpp"
#include <algorithm>
#include <unordered_map>
#include <list>

struct EvalEntry {
    u64 zobristKey;
    int score;
};

class EvalTable {
    private:
        static const size_t maxSize = 2000000;
        std::unordered_map<uint64_t, std::list<EvalEntry>::iterator> table;
        std::list<EvalEntry> entryList;
    public:
        void updateEntry(const u64 &zobristKey, const int &score) {
            auto it = table.find(zobristKey);

            if (it != table.end()) {
                it->second->score = score;
                entryList.splice(entryList.begin(), entryList, it->second);
            } else {
                if (table.size() >= maxSize) {
                    auto last = entryList.end();
                    --last;
                    table.erase(last->zobristKey);
                    entryList.pop_back();
                }

                entryList.push_front({zobristKey, score});
                table[zobristKey] = entryList.begin();
            }
        }

        const EvalEntry* getEntry(const u64 &zobristKey) const {
            auto it = table.find(zobristKey);
            return (it != table.end()) ? &(*(it->second)) : nullptr;
        }

        void clear() {
            table.clear();
            entryList.clear();
        }
};
