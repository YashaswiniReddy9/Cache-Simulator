#include "Metrics.h"
#include <sstream>
#include <iomanip>

double Metrics::l1HitRatio() const { return totalRequests ? (double)l1Hits / totalRequests : 0.0; }
double Metrics::l2HitRatio() const { return totalRequests ? (double)l2Hits / totalRequests : 0.0; }
double Metrics::overallHitRatio() const { return totalRequests ? (double)totalHits() / totalRequests : 0.0; }
double Metrics::missRatio() const { return totalRequests ? (double)misses / totalRequests : 0.0; }
double Metrics::averageAccessCost() const { return totalRequests ? (double)totalAccessCost / totalRequests : 0.0; }

std::string Metrics::toJson() const {
    std::ostringstream out;
    out << std::fixed << std::setprecision(6);
    out << "{\"totalRequests\":" << totalRequests
        << ",\"l1Hits\":" << l1Hits << ",\"l2Hits\":" << l2Hits
        << ",\"totalHits\":" << totalHits() << ",\"cacheMisses\":" << misses
        << ",\"l1HitRatio\":" << l1HitRatio() << ",\"l2HitRatio\":" << l2HitRatio()
        << ",\"overallHitRatio\":" << overallHitRatio() << ",\"missRatio\":" << missRatio()
        << ",\"totalEvictions\":" << (l1Evictions + l2Evictions)
        << ",\"l1Evictions\":" << l1Evictions << ",\"l2Evictions\":" << l2Evictions
        << ",\"averageAccessCost\":" << averageAccessCost()
        << ",\"totalAccessCost\":" << totalAccessCost << "}";
    return out.str();
}
