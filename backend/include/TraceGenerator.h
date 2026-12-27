#pragma once
#include <vector>
#include <string>

struct TraceRequest {
    int id;
    std::string operation;
};

class TraceGenerator {
public:
    static std::vector<TraceRequest> generate(const std::string& type, int requestCount,
                                              int uniqueItems, int readPercent, int seed);
};
