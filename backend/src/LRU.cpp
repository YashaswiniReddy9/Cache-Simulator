#include "LRU.h"

int LRU::chooseVictim(const std::list<int>& lruOrder) {
    if (lruOrder.empty()) return -1;
    return lruOrder.front();
}
