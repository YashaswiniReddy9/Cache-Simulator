#include "TraceGenerator.h"
#include <random>
#include <cmath>

std::vector<TraceRequest> TraceGenerator::generate(const std::string& type, int requestCount,
                                                    int uniqueItems, int readPercent, int seed) {
    std::vector<TraceRequest> result;
    if (requestCount < 1) requestCount = 1;
    if (uniqueItems < 1) uniqueItems = 1;
    if (readPercent < 0) readPercent = 0;
    if (readPercent > 100) readPercent = 100;

    std::mt19937 randomEngine(seed);
    std::uniform_int_distribution<int> idDistribution(0, uniqueItems - 1);
    std::uniform_int_distribution<int> percentDistribution(1, 100);

    for (int i = 0; i < requestCount; ++i) {
        int id = 0;
        if (type == "Locality-heavy") {
            std::uniform_int_distribution<int> hotDistribution(0, (uniqueItems < 5 ? uniqueItems : 5) - 1);
            std::uniform_int_distribution<int> choice(1, 10);
            id = choice(randomEngine) <= 8 ? hotDistribution(randomEngine) : idDistribution(randomEngine);
        } else if (type == "Scan-heavy") {
            id = i % uniqueItems;
        } else if (type == "Cyclic") {
            id = i % uniqueItems;
        } else {
            id = idDistribution(randomEngine);
        }

        TraceRequest request;
        request.id = id;
        request.operation = percentDistribution(randomEngine) <= readPercent ? "READ" : "WRITE";
        result.push_back(request);
    }
    return result;
}
