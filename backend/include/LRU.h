#pragma once
#include "Cache.h"

// LRU policy: the oldest recently used entry is removed first.
class LRU {
public:
    static int chooseVictim(const std::list<int>& lruOrder);
};
