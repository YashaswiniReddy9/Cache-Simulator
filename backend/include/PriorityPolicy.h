#pragma once
#include "Cache.h"

// Priority policy: lowest priority is removed first.
// Frequency breaks ties, then least recent access is used.
class PriorityPolicy {
public:
    static int chooseVictim(const std::unordered_map<int, CacheEntry>& table);
};
