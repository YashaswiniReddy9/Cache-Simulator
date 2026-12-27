#pragma once
#include "Cache.h"
#include <queue>

struct LFUHeapItem {
    int id;
    int frequency;
    long long lastAccess;
};

struct LFUCompare {
    bool operator()(const LFUHeapItem& a, const LFUHeapItem& b) const {
        if (a.frequency != b.frequency) return a.frequency > b.frequency;
        return a.lastAccess > b.lastAccess;
    }
};

// LFU policy: lowest frequency, then least recent access, wins eviction.
class LFU {
public:
    static int chooseVictim(const std::unordered_map<int, CacheEntry>& table);
};
