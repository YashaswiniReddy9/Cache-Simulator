#include "LFU.h"

int LFU::chooseVictim(const std::unordered_map<int, CacheEntry>& table) {
    if (table.empty()) return -1;
    std::priority_queue<LFUHeapItem, std::vector<LFUHeapItem>, LFUCompare> heap;
    for (const auto& item : table) {
        heap.push({ item.first, item.second.frequency, item.second.lastAccess });
    }
    return heap.top().id;
}
