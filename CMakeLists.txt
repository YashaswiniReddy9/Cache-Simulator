cmake_minimum_required(VERSION 3.16)
project(MultiLevelCacheSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(cache_simulator
    backend/src/main.cpp
    backend/src/TraceGenerator.cpp
    backend/src/Metrics.cpp
    backend/src/Cache.cpp
    backend/src/LRU.cpp
    backend/src/LFU.cpp
    backend/src/PriorityPolicy.cpp
    backend/src/Simulator.cpp
)

target_include_directories(cache_simulator PRIVATE backend/include)

if(WIN32)
    target_link_libraries(cache_simulator PRIVATE ws2_32)
endif()

enable_testing()
add_executable(cache_tests
    backend/tests/cache_tests.cpp
    backend/src/TraceGenerator.cpp
    backend/src/Metrics.cpp
    backend/src/Cache.cpp
    backend/src/LRU.cpp
    backend/src/LFU.cpp
    backend/src/PriorityPolicy.cpp
    backend/src/Simulator.cpp
)
target_include_directories(cache_tests PRIVATE backend/include)
add_test(NAME cache_tests COMMAND cache_tests)
