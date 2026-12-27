#include "PriorityPolicy.h"

int PriorityPolicy::chooseVictim(const std::unordered_map<int, CacheEntry>& table) {
    if (table.empty()) return -1;
    int victim = -1;
    int lowestPriority = 2147483647;
    int lowestFrequency = 2147483647;
    long long oldestAccess = 9223372036854775807LL;
    for (const auto& item : table) {
        const CacheEntry& entry = item.second;
        if (entry.priority < lowestPriority ||
            (entry.priority == lowestPriority && entry.frequency < lowestFrequency) ||
            (entry.priority == lowestPriority && entry.frequency == lowestFrequency &&
             entry.lastAccess < oldestAccess)) {
            victim = item.first;
            lowestPriority = entry.priority;
            lowestFrequency = entry.frequency;
            oldestAccess = entry.lastAccess;
        }
    }
    return victim;
}
