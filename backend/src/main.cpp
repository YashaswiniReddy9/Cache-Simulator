#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#endif

#include "Simulator.h"
#include "TraceGenerator.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstring>
#include <chrono>
#include <algorithm>
#include <vector>

static Simulator simulator;
static std::vector<TraceRequest> trace;

static std::string jsonString(const std::string& value) {
    std::ostringstream out;
    out << '"';
    for (unsigned char c : value) {
        if (c == '"' || c == '\\') out << '\\';
        if (c == '\b') out << "\\b";
        else if (c == '\f') out << "\\f";
        else if (c == '\n') out << "\\n";
        else if (c == '\r') out << "\\r";
        else if (c == '\t') out << "\\t";
        else if (c >= 32) out << c;
    }
    out << '"';
    return out.str();
}

static std::string readFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return "";
    std::ostringstream out;
    out << file.rdbuf();
    return out.str();
}

static std::string findStringValue(const std::string& json, const std::string& key) {
    std::string needle = "\"" + key + "\"";
    std::size_t pos = json.find(needle);
    if (pos == std::string::npos) return "";
    pos = json.find(':', pos);
    if (pos == std::string::npos) return "";
    pos = json.find('"', pos);
    if (pos == std::string::npos) return "";
    std::size_t end = json.find('"', pos + 1);
    if (end == std::string::npos) return "";
    return json.substr(pos + 1, end - pos - 1);
}

static int findIntValue(const std::string& json, const std::string& key, int fallback = 0) {
    std::string needle = "\"" + key + "\"";
    std::size_t pos = json.find(needle);
    if (pos == std::string::npos) return fallback;
    pos = json.find(':', pos);
    if (pos == std::string::npos) return fallback;
    try { return std::stoi(json.substr(pos + 1)); } catch (...) { return fallback; }
}

static std::vector<TraceRequest> parseJsonTrace(const std::string& json) {
    std::vector<TraceRequest> result;
    std::size_t pos = 0;
    while ((pos = json.find("\"id\"", pos)) != std::string::npos) {
        pos = json.find(':', pos);
        int id = std::stoi(json.substr(pos + 1));
        TraceRequest request;
        request.id = id;
        request.operation = "READ";
        result.push_back(request);
    }

    pos = 0;
    std::size_t index = 0;
    while ((pos = json.find("\"operation\"", pos)) != std::string::npos) {
        pos = json.find(':', pos);
        pos = json.find('"', pos);
        std::size_t end = json.find('"', pos + 1);
        if (index < result.size()) result[index].operation = json.substr(pos + 1, end - pos - 1);
        index++;
    }
    return result;
}

static CacheConfig parseConfig(const std::string& json) {
    CacheConfig config;
    config.l1Capacity = findIntValue(json, "l1Capacity", 64);
    config.l2Capacity = findIntValue(json, "l2Capacity", 256);
    config.l1Cost = findIntValue(json, "l1Cost", 1);
    config.l2Cost = findIntValue(json, "l2Cost", 5);
    config.memoryCost = findIntValue(json, "memoryCost", 100);
    std::string mode = findStringValue(json, "mode");
    std::string policy = findStringValue(json, "policy");
    if (!mode.empty()) config.mode = mode;
    if (!policy.empty()) config.policy = policy;
    return config;
}

static std::string cacheJson(const Cache& cache, const std::string& level) {
    std::ostringstream out;
    out << "{\"level\":" << jsonString(level) << ",\"capacity\":" << cache.getCapacity()
        << ",\"size\":" << cache.size() << ",\"policy\":" << jsonString(cache.getPolicy())
        << ",\"entries\":[";
    bool first = true;
    for (const CacheEntry& entry : cache.entriesInAccessOrder()) {
        if (!first) out << ",";
        first = false;
        out << "{\"id\":" << entry.id << ",\"frequency\":" << entry.frequency
            << ",\"priority\":" << entry.priority << ",\"lastAccess\":" << entry.lastAccess
            << ",\"level\":" << jsonString(level) << "}";
    }
    out << "]}";
    return out.str();
}

static std::vector<TraceRequest> parseCsv(const std::string& csv) {
    std::vector<TraceRequest> result;
    std::istringstream input(csv);
    std::string line;
    bool headerSkipped = false;
    while (std::getline(input, line)) {
        if (!headerSkipped) {
            headerSkipped = true;
            if (line.find("id") != std::string::npos) continue;
        }
        if (line.empty()) continue;
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream row(line);
        int id = 0;
        std::string operation = "READ";
        row >> id;
        row >> operation;
        if (operation.empty()) operation = "READ";
        result.push_back({ id, operation == "WRITE" ? "WRITE" : "READ" });
    }
    return result;
}

static std::string benchmarkJson(const std::string& json) {
    CacheConfig config = parseConfig(json);
    std::vector<TraceRequest> benchmarkTrace = trace;
    std::size_t pos = json.find("\"trace\"");
    if (pos != std::string::npos) {
        std::string traceJson = json.substr(pos);
        if (traceJson.find("trace") != std::string::npos) {
            std::vector<TraceRequest> supplied = parseJsonTrace(json);
            if (!supplied.empty()) benchmarkTrace = supplied;
        }
    }

    std::ostringstream out;
    out << "{\"benchmarks\":[";
    const char* policies[] = { "LRU", "LFU", "Priority" };
    for (int i = 0; i < 3; ++i) {
        if (i > 0) out << ",";
        config.policy = policies[i];
        Simulator bench;
        bench.configure(config);
        bench.setTrace(benchmarkTrace);
        auto start = std::chrono::steady_clock::now();
        bench.runAll();
        auto end = std::chrono::steady_clock::now();
        double milliseconds = std::chrono::duration<double, std::milli>(end - start).count();
        const Metrics& metrics = bench.metrics();
        out << "{\"algorithm\":" << jsonString(policies[i])
            << ",\"totalHits\":" << metrics.totalHits()
            << ",\"totalMisses\":" << metrics.misses
            << ",\"hitRatio\":" << metrics.overallHitRatio()
            << ",\"evictions\":" << (metrics.l1Evictions + metrics.l2Evictions)
            << ",\"averageAccessCost\":" << metrics.averageAccessCost()
            << ",\"executionTimeMs\":" << milliseconds << "}";
    }
    out << "]}";
    return out.str();
}

static std::string historyJson() {
    std::ostringstream out;
    out << "{\"history\":[";
    bool first = true;
    for (const HistoryRecord& record : simulator.history()) {
        if (!first) out << ",";
        first = false;
        out << "{\"requestNumber\":" << record.requestNumber
            << ",\"id\":" << record.id
            << ",\"operation\":" << jsonString(record.operation)
            << ",\"l1Result\":" << jsonString(record.l1Result)
            << ",\"l2Result\":" << jsonString(record.l2Result)
            << ",\"finalResult\":" << jsonString(record.finalResult)
            << ",\"cacheAction\":" << jsonString(record.cacheAction)
            << ",\"accessCost\":" << record.accessCost << "}";
    }
    out << "]}";
    return out.str();
}

static void sendResponse(int socketId, int statusCode, const std::string& contentType,
                         const std::string& body) {
    std::string status = statusCode == 200 ? "200 OK" :
                         statusCode == 404 ? "404 Not Found" : "400 Bad Request";
    std::ostringstream response;
    response << "HTTP/1.1 " << status << "\r\n"
             << "Content-Type: " << contentType << "\r\n"
             << "Content-Length: " << body.size() << "\r\n"
             << "Access-Control-Allow-Origin: *\r\n"
             << "Access-Control-Allow-Headers: Content-Type\r\n"
             << "Connection: close\r\n\r\n" << body;
    std::string text = response.str();
    send(socketId, text.c_str(), (int)text.size(), 0);
}

static std::string extractRequestBody(const std::string& request) {
    std::size_t separator = request.find("\r\n\r\n");
    if (separator == std::string::npos) return "";
    return request.substr(separator + 4);
}

static std::string handleRequest(const std::string& method, const std::string& path,
                                 const std::string& body) {
    if (method == "GET" && path == "/api/health")
        return "{\"status\":\"ok\",\"backend\":\"C++17\",\"message\":\"Cache simulator running\"}";
    if (method == "POST" && path == "/api/config") {
        CacheConfig config = parseConfig(body);
        simulator.configure(config);
        return "{\"status\":\"configured\"}";
    }
    if (method == "POST" && path == "/api/trace/generate") {
        std::string type = findStringValue(body, "type");
        if (type.empty()) type = "Random";
        int count = findIntValue(body, "count", 100);
        int unique = findIntValue(body, "uniqueItems", 20);
        int readPercent = findIntValue(body, "readPercent", 70);
        int seed = findIntValue(body, "seed", 1);
        trace = TraceGenerator::generate(type, count, unique, readPercent, seed);
        simulator.setTrace(trace);
        std::ostringstream out;
        out << "{\"status\":\"generated\",\"count\":" << trace.size() << ",\"trace\":[";
        for (std::size_t i = 0; i < trace.size(); ++i) {
            if (i > 0) out << ",";
            out << "{\"id\":" << trace[i].id << ",\"operation\":" << jsonString(trace[i].operation) << "}";
        }
        out << "]}";
        return out.str();
    }
    if (method == "POST" && path == "/api/trace/upload") {
        trace = parseCsv(body);
        simulator.setTrace(trace);
        return "{\"status\":\"uploaded\",\"count\":" + std::to_string(trace.size()) + "}";
    }
    if (method == "POST" && path == "/api/simulation/start") {
        std::size_t pos = body.find("\"trace\"");
        if (pos != std::string::npos) {
            std::vector<TraceRequest> supplied = parseJsonTrace(body);
            if (!supplied.empty()) trace = supplied;
        }
        CacheConfig config = parseConfig(body);
        simulator.configure(config);
        simulator.setTrace(trace);
        return "{\"status\":\"started\",\"position\":0,\"traceSize\":" + std::to_string(trace.size()) + "}";
    }
    if (method == "POST" && path == "/api/simulation/step") {
        HistoryRecord record = simulator.step();
        std::ostringstream out;
        out << "{\"position\":" << simulator.position()
            << ",\"traceSize\":" << simulator.traceSize()
            << ",\"record\":" << "{\"requestNumber\":" << record.requestNumber
            << ",\"id\":" << record.id << ",\"operation\":" << jsonString(record.operation)
            << ",\"l1Result\":" << jsonString(record.l1Result)
            << ",\"l2Result\":" << jsonString(record.l2Result)
            << ",\"finalResult\":" << jsonString(record.finalResult)
            << ",\"cacheAction\":" << jsonString(record.cacheAction)
            << ",\"accessCost\":" << record.accessCost << "}}";
        return out.str();
    }
    if (method == "POST" && path == "/api/simulation/reset") {
        simulator.reset();
        return "{\"status\":\"reset\",\"position\":0}";
    }
    if (method == "POST" && path == "/api/simulation/run") {
        simulator.runAll();
        return "{\"status\":\"completed\",\"position\":" + std::to_string(simulator.position()) + "}";
    }
    if (method == "GET" && path == "/api/simulation/status")
        return "{\"position\":" + std::to_string(simulator.position()) +
               ",\"traceSize\":" + std::to_string(simulator.traceSize()) + "}";
    if (method == "GET" && path == "/api/cache")
        return "{\"l1\":" + cacheJson(simulator.l1(), "L1") +
               ",\"l2\":" + cacheJson(simulator.l2(), "L2") + "}";
    if (method == "GET" && path == "/api/metrics")
        return simulator.metrics().toJson();
    if (method == "GET" && path == "/api/history")
        return historyJson();
    if (method == "POST" && path == "/api/benchmark")
        return benchmarkJson(body);
    if (method == "GET" && path == "/api/report")
        return benchmarkJson("{}");
    return "";
}

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Failed to initialize Winsock\n";
        return 1;
    }
#endif

    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        std::cerr << "Failed to create server socket\n";
        return 1;
    }

    int reuse = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse));

    sockaddr_in address;
    std::memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(8080);

    if (bind(serverSocket, (sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Failed to bind port 8080\n";
        return 1;
    }
    listen(serverSocket, 20);
    std::cout << "Cache Simulator running at http://localhost:8080\n";

    while (true) {
        sockaddr_in clientAddress;
#ifdef _WIN32
        int clientLength = sizeof(clientAddress);
#else
        socklen_t clientLength = sizeof(clientAddress);
#endif
        int clientSocket = accept(serverSocket, (sockaddr*)&clientAddress, &clientLength);
        if (clientSocket < 0) continue;

        char buffer[8192];
        std::string request;
        int received = 0;
        while ((received = recv(clientSocket, buffer, sizeof(buffer) - 1, 0)) > 0) {
            buffer[received] = '\0';
            request.append(buffer, received);
            std::size_t headerEnd = request.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                std::size_t lengthStart = request.find("Content-Length:");
                if (lengthStart == std::string::npos) lengthStart = request.find("content-length:");
                if (lengthStart != std::string::npos) {
                    std::size_t colon = request.find(':', lengthStart);
                    int contentLength = std::stoi(request.substr(colon + 1));
                    if ((int)request.size() >= (int)headerEnd + 4 + contentLength) break;
                } else {
                    break;
                }
            }
        }

        std::istringstream requestLine(request);
        std::string method;
        std::string path;
        std::string protocol;
        requestLine >> method >> path >> protocol;

        if (path.find('?') != std::string::npos) path = path.substr(0, path.find('?'));
        if (method == "OPTIONS") {
            sendResponse(clientSocket, 200, "text/plain", "");
        } else if (path.rfind("/api/", 0) == 0) {
            std::string body = extractRequestBody(request);
            std::string response = handleRequest(method, path, body);
            if (response.empty()) sendResponse(clientSocket, 404, "application/json",
                                               "{\"error\":\"Endpoint not found\"}");
            else sendResponse(clientSocket, 200, "application/json", response);
        } else {
            std::string filePath = "frontend/index.html";
            std::string contentType = "text/html";
            if (path == "/css/style.css") {
                filePath = "frontend/css/style.css";
                contentType = "text/css";
            } else if (path == "/js/app.js") {
                filePath = "frontend/js/app.js";
                contentType = "application/javascript";
            } else if (path == "/js/dashboard.js") {
                filePath = "frontend/js/dashboard.js";
                contentType = "application/javascript";
            } else if (path == "/js/charts.js") {
                filePath = "frontend/js/charts.js";
                contentType = "application/javascript";
            } else if (path == "/js/simulation.js") {
                filePath = "frontend/js/simulation.js";
                contentType = "application/javascript";
            } else if (path != "/" && path != "/index.html") {
                filePath = "frontend" + path;
            }
            std::string fileBody = readFile(filePath);
            if (fileBody.empty()) sendResponse(clientSocket, 404, "text/plain", "Not found");
            else sendResponse(clientSocket, 200, contentType, fileBody);
        }

#ifdef _WIN32
        closesocket(clientSocket);
#else
        close(clientSocket);
#endif
    }
}
