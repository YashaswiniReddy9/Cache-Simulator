#include "Simulator.h"

Simulator::Simulator() {
    configure(config);
}

void Simulator::configure(const CacheConfig& newConfig) {
    config = newConfig;
    l1Cache.configure(config.l1Capacity, config.policy);
    l2Cache.configure(config.l2Capacity, config.policy);
}

void Simulator::setTrace(const std::vector<TraceRequest>& newTrace) {
    trace = newTrace;
    reset();
}

void Simulator::reset() {
    currentIndex = 0;
    stats = Metrics();
    historyRecords.clear();
    l1Cache.clear();
    l2Cache.clear();
}

HistoryRecord Simulator::step() {
    HistoryRecord record;
    record.requestNumber = (int)currentIndex + 1;
    if (currentIndex >= trace.size()) {
        record.id = -1;
        record.operation = "";
        record.l1Result = "N/A";
        record.l2Result = "N/A";
        record.finalResult = "N/A";
        record.cacheAction = "No request";
        record.accessCost = 0;
        return record;
    }

    TraceRequest request = trace[currentIndex];
    long long timestamp = (long long)currentIndex + 1;
    record.id = request.id;
    record.operation = request.operation;
    record.l1Result = "Miss";
    record.l2Result = "Miss";
    record.finalResult = "Miss";
    record.cacheAction = "Main memory insert";

    stats.totalRequests++;
    if (l1Cache.lookup(request.id, timestamp)) {
        record.l1Result = "Hit";
        record.finalResult = "L1 Hit";
        record.cacheAction = "L1 lookup";
        record.accessCost = config.l1Cost;
        stats.l1Hits++;
    } else if (l2Cache.lookup(request.id, timestamp)) {
        record.l2Result = "Hit";
        record.finalResult = "L2 Hit";
        record.accessCost = config.l2Cost;
        stats.l2Hits++;

        if (config.mode == "Exclusive") l2Cache.erase(request.id);

        if (config.mode == "Inclusive" || config.mode == "Exclusive") {
            if ((int)l1Cache.size() >= config.l1Capacity) {
                int evicted = l1Cache.evict(timestamp);
                if (evicted >= 0) stats.l1Evictions++;
            }
            l1Cache.insert(request.id, timestamp);
            record.cacheAction = "Promoted L2 to L1";
            record.accessCost += config.l1Cost;
        }
    } else {
        record.finalResult = "Memory Miss";
        record.accessCost = config.l1Cost + config.l2Cost + config.memoryCost;
        stats.misses++;

        if (config.mode == "Inclusive") {
            if ((int)l2Cache.size() >= config.l2Capacity) {
                int evicted = l2Cache.evict(timestamp);
                if (evicted >= 0) stats.l2Evictions++;
            }
            l2Cache.insert(request.id, timestamp);
            if ((int)l1Cache.size() >= config.l1Capacity) {
                int evicted = l1Cache.evict(timestamp);
                if (evicted >= 0) stats.l1Evictions++;
            }
            l1Cache.insert(request.id, timestamp);
        } else {
            if ((int)l2Cache.size() >= config.l2Capacity) {
                int evicted = l2Cache.evict(timestamp);
                if (evicted >= 0) stats.l2Evictions++;
            }
            l2Cache.insert(request.id, timestamp);
        }
        record.cacheAction = config.mode == "Inclusive"
            ? "Inserted L1 and L2" : "Inserted in L1";
    }

    stats.totalAccessCost += record.accessCost;
    historyRecords.push_back(record);
    currentIndex++;
    return record;
}

void Simulator::runAll() {
    while (currentIndex < trace.size()) step();
}

std::size_t Simulator::position() const { return currentIndex; }
std::size_t Simulator::traceSize() const { return trace.size(); }
const Metrics& Simulator::metrics() const { return stats; }
const std::vector<HistoryRecord>& Simulator::history() const { return historyRecords; }
const Cache& Simulator::l1() const { return l1Cache; }
const Cache& Simulator::l2() const { return l2Cache; }
