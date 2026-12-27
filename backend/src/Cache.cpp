#include "Cache.h"
#include "LRU.h"
#include "LFU.h"
#include "PriorityPolicy.h"

Cache::Cache() {}

void Cache::configure(int capacityValue, const std::string& policyValue) {
    capacity = capacityValue > 0 ? capacityValue : 1;
    policy = policyValue;
}

bool Cache::contains(int id) const {
    return table.find(id) != table.end();
}

bool Cache::lookup(int id, long long timestamp) {
    auto found = table.find(id);
    if (found == table.end()) return false;
    found->second.frequency++;
    found->second.lastAccess = timestamp;
    orderedMetadata[id] = found->second;

    lruOrder.remove(id);
    lruOrder.push_back(id);
    return true;
}

bool Cache::insert(int id, long long timestamp, int priority) {
    if (contains(id)) {
        lookup(id, timestamp);
        return true;
    }
    if ((int)table.size() >= capacity) evict(timestamp);

    CacheEntry entry;
    entry.id = id;
    entry.frequency = 1;
    entry.priority = priority;
    entry.lastAccess = timestamp;
    table[id] = entry;
    lruOrder.push_back(id);
    orderedMetadata[id] = entry;
    return true;
}

bool Cache::erase(int id) {
    auto found = table.find(id);
    if (found == table.end()) return false;
    table.erase(found);
    lruOrder.remove(id);
    orderedMetadata.erase(id);
    return true;
}

void Cache::updatePriority(int id, int priority) {
    auto found = table.find(id);
    if (found == table.end()) return;
    found->second.priority = priority;
    orderedMetadata[id] = found->second;
}

int Cache::evict(long long timestamp) {
    if (table.empty()) return -1;
    int victim = -1;
    if (policy == "LRU") victim = LRU::chooseVictim(lruOrder);
    else if (policy == "LFU") victim = LFU::chooseVictim(table);
    else victim = PriorityPolicy::chooseVictim(table);

    if (victim != -1) erase(victim);
    return victim;
}

void Cache::clear() {
    table.clear();
    lruOrder.clear();
    orderedMetadata.clear();
}

std::vector<CacheEntry> Cache::entriesInAccessOrder() const {
    std::vector<CacheEntry> result;
    for (int id : lruOrder) {
        auto found = table.find(id);
        if (found != table.end()) result.push_back(found->second);
    }
    return result;
}

std::size_t Cache::size() const { return table.size(); }
int Cache::getCapacity() const { return capacity; }
std::string Cache::getPolicy() const { return policy; }

CacheEntry Cache::getEntry(int id) const {
    auto found = table.find(id);
    if (found == table.end()) return CacheEntry();
    return found->second;
}
