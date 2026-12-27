# Multi-Level Cache Replacement and Retrieval Optimization Simulator

A complete C++17 and web application that simulates L1/L2 cache behavior with LRU, LFU, and priority replacement.

## Features

- Inclusive and exclusive cache modes
- LRU, LFU, and priority-aware replacement
- Locality-heavy, scan-heavy, cyclic, and random traces
- CSV trace upload and download
- Step, pause, resume, reset, and run-all controls
- Real-time cache contents and request history
- Chart.js analytics and benchmark reports

## Requirements

- C++17 compiler
- CMake 3.16 or newer
- A modern browser
- Windows: Winsock is linked automatically

## Build

```powershell
cd C:\project
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

If MinGW is not installed, use a Visual Studio generator:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

## Run

```powershell
.\build\cache_simulator.exe
```

Open **http://localhost:8080**.

Run tests:

```powershell
ctest --test-dir build --output-on-failure
```

## How it works

Each request is checked in L1, then L2, then main memory. An L1 hit costs the L1 access cost. An L2 hit costs the L2 access cost. A miss costs L1 access + L2 access + main-memory access. In inclusive mode, data found in L1 is also kept in L2. In exclusive mode, promoted or inserted data exists in only one level.

### Data structures

- `unordered_map`: O(1)-average cache lookup.
- Doubly linked list: maintains LRU recency order.
- `priority_queue`: LFU eviction candidates and priority-aware heap support.
- `std::map`: ordered cache metadata for tree-based indexing.

### LFU tie-breaking

LFU removes the smallest frequency. If frequencies tie, the oldest `lastAccess` timestamp is removed first. Heap entries are refreshed after lookup and insert operations.

### Priority policy

Priority first compares the numeric priority. Lower values are evicted before higher values. Access frequency breaks priority ties, and least-recently-used order breaks frequency ties.

## API

- `GET /api/health`
- `POST /api/config`
- `POST /api/trace/generate`
- `POST /api/trace/upload`
- `POST /api/simulation/start`
- `POST /api/simulation/step`
- `POST /api/simulation/reset`
- `POST /api/simulation/run`
- `GET /api/simulation/status`
- `GET /api/cache`
- `GET /api/metrics`
- `GET /api/history`
- `POST /api/benchmark`
- `GET /api/report`

Sample trace and report files are in `traces/` and `reports/`.
