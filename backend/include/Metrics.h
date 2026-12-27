#pragma once
#include <cstddef>
#include <string>

struct Metrics {
    long long totalRequests = 0;
    long long l1Hits = 0;
    long long l2Hits = 0;
    long long misses = 0;
    long long l1Evictions = 0;
    long long l2Evictions = 0;
    long long totalAccessCost = 0;

    long long totalHits() const { return l1Hits + l2Hits; }
    double l1HitRatio() const;
    double l2HitRatio() const;
    double overallHitRatio() const;
    double missRatio() const;
    double averageAccessCost() const;
    std::string toJson() const;
};
