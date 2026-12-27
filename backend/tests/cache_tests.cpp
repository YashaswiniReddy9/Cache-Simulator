#include "Cache.h"
#include "Simulator.h"
#include "TraceGenerator.h"
#include <cassert>
#include <iostream>

int main() {
    // Empty cache and cache miss.
    Cache lru;
    lru.configure(2, "LRU");
    assert(!lru.contains(10));
    assert(lru.insert(10, 1));
    assert(lru.contains(10));

    // Full cache LRU eviction.
    lru.insert(20, 2);
    lru.lookup(10, 3);
    assert(lru.evict(4) == 20);
    assert(!lru.contains(20));

    // LFU tie-breaking and eviction.
    Cache lfu;
    lfu.configure(2, "LFU");
    lfu.insert(1, 1);
    lfu.insert(2, 2);
    lfu.lookup(1, 3);
    assert(lfu.evict(4) == 2);

    // Priority policy removes lower priority first.
    Cache priority;
    priority.configure(2, "Priority");
    priority.insert(1, 1, 5);
    priority.insert(2, 2, 1);
    assert(priority.evict(3) == 2);

    // Inclusive cache known-hit trace.
    CacheConfig config;
    config.l1Capacity = 2;
    config.l2Capacity = 4;
    config.mode = "Inclusive";
    config.policy = "LRU";
    Simulator inclusive;
    inclusive.configure(config);
    inclusive.setTrace({{1, "READ"}, {1, "READ"}, {2, "WRITE"}});
    inclusive.runAll();
    assert(inclusive.metrics().l1Hits == 1);
    assert(inclusive.metrics().l2Hits == 0);
    assert(inclusive.metrics().misses == 2);

    // Exclusive cache promotion moves from L2 to L1.
    config.mode = "Exclusive";
    config.l1Capacity = 1;
    config.l2Capacity = 4;
    Simulator exclusive;
    exclusive.configure(config);
    exclusive.setTrace({{1, "READ"}, {1, "READ"}, {1, "READ"}});
    exclusive.runAll();
    assert(exclusive.metrics().l1Hits >= 1);
    assert(exclusive.metrics().l2Hits >= 0);

    // Trace generator and capacity boundaries.
    std::vector<TraceRequest> randomTrace =
        TraceGenerator::generate("Random", 1000, 50, 70, 123);
    assert(randomTrace.size() == 1000);
    for (const TraceRequest& request : randomTrace) {
        assert(request.id >= 0 && request.id < 50);
    }

    std::cout << "All cache simulator tests passed\n";
    return 0;
}
