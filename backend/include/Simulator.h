#pragma once
#include "Cache.h"
#include "Metrics.h"
#include "TraceGenerator.h"
#include <deque>

struct HistoryRecord {
    int requestNumber;
    int id;
    std::string operation;
    std::string l1Result;
    std::string l2Result;
    std::string finalResult;
    std::string cacheAction;
    long long accessCost;
};

struct CacheConfig {
    int l1Capacity = 64;
    int l2Capacity = 256;
    long long l1Cost = 1;
    long long l2Cost = 5;
    long long memoryCost = 100;
    std::string mode = "Inclusive";
    std::string policy = "LRU";
};

class Simulator {
public:
    Simulator();
    void configure(const CacheConfig& config);
    void setTrace(const std::vector<TraceRequest>& trace);
    void reset();
    HistoryRecord step();
    void runAll();

    std::size_t position() const;
    std::size_t traceSize() const;
    const Metrics& metrics() const;
    const std::vector<HistoryRecord>& history() const;
    const Cache& l1() const;
    const Cache& l2() const;

private:
    CacheConfig config;
    Cache l1Cache;
    Cache l2Cache;
    std::vector<TraceRequest> trace;
    std::size_t currentIndex = 0;
    Metrics stats;
    std::vector<HistoryRecord> historyRecords;
};
