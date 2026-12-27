#pragma once

#include <unordered_map>
#include <list>
#include <map>
#include <queue>
#include <vector>
#include <string>

struct CacheEntry {
    int id = 0;
    int frequency = 0;
    int priority = 1;
    long long lastAccess = 0;
};

class Cache {
public:
    Cache();
    void configure(int capacity, const std::string& policy);

    bool contains(int id) const;
    bool lookup(int id, long long timestamp);
    bool insert(int id, long long timestamp, int priority = 1);
    bool erase(int id);
    void updatePriority(int id, int priority);
    int evict(long long timestamp);
    void clear();

    std::vector<CacheEntry> entriesInAccessOrder() const;
    std::size_t size() const;
    int getCapacity() const;
    std::string getPolicy() const;
    CacheEntry getEntry(int id) const;

private:
    int capacity = 0;
    std::string policy = "LRU";
    std::unordered_map<int, CacheEntry> table;
    std::list<int> lruOrder;
    std::map<int, CacheEntry> orderedMetadata;
};
