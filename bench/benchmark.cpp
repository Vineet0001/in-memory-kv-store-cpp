// Benchmark: simulates a read-heavy workload against the store.
//
// Workload (cache-aside pattern): for each request, try get(key); on a miss,
// put(key) as if the value had been loaded from a slower source.
// Keys follow an 80/20 pattern: 80% of requests hit a "hot" 20% of the key
// space, the rest are spread over the remaining keys. The key space is
// 4x the capacity, so the cache can never hold everything.
//
// What it shows:
// 1. Time per request stays roughly flat as capacity grows 100x, which is
//    what O(1) operations predict (some growth is expected from CPU cache
//    misses as the data gets larger).
// 2. LRU gets a higher hit rate than FIFO on this skewed workload, because
//    it keeps recently used hot keys instead of evicting by insert order.
//
// Build with optimizations (make bench uses -O2), otherwise timings mean little.

#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <vector>

#include "fifo_policy.hpp"
#include "kv_store.hpp"
#include "lru_policy.hpp"

namespace {

volatile long long sink = 0;  // stops the compiler from optimizing work away

struct Result {
    double nsPerRequest;
    double hitRate;
    std::size_t evictions;
};

std::vector<int> makeRequests(std::size_t capacity, std::size_t count, unsigned seed) {
    const int keySpace = static_cast<int>(capacity * 4);
    const int hotKeys = keySpace / 5;

    std::mt19937 rng(seed);
    std::bernoulli_distribution isHot(0.8);
    std::uniform_int_distribution<int> hot(0, hotKeys - 1);
    std::uniform_int_distribution<int> cold(hotKeys, keySpace - 1);

    std::vector<int> requests(count);
    for (auto& key : requests) {
        key = isHot(rng) ? hot(rng) : cold(rng);
    }
    return requests;
}

template <typename Policy>
Result run(std::size_t capacity, const std::vector<int>& requests) {
    KVStore<int, int> store(capacity, std::make_unique<Policy>());
    long long checksum = 0;

    const auto start = std::chrono::steady_clock::now();
    for (int key : requests) {
        auto value = store.get(key);
        if (value) {
            checksum += *value;
        } else {
            store.put(key, key);
        }
    }
    const auto end = std::chrono::steady_clock::now();

    sink = sink + checksum;
    const double totalNs = std::chrono::duration<double, std::nano>(end - start).count();
    return {totalNs / static_cast<double>(requests.size()), store.stats().hitRate(),
            store.stats().evictions};
}

void printRow(std::size_t capacity, const char* policy, const Result& r) {
    std::cout << std::setw(10) << capacity << std::setw(8) << policy << std::setw(16)
              << std::fixed << std::setprecision(1) << r.nsPerRequest << std::setw(12)
              << std::setprecision(1) << r.hitRate * 100.0 << '%' << std::setw(14)
              << r.evictions << '\n';
}

}  // namespace

int main() {
    const std::size_t requestsPerRun = 2'000'000;
    const unsigned seed = 42;  // fixed seed so runs are repeatable
    const std::size_t capacities[] = {1'000, 10'000, 100'000};

    std::cout << "Requests per run: " << requestsPerRun
              << " (80% of requests go to 20% of keys; key space = 4x capacity)\n\n";
    std::cout << std::setw(10) << "capacity" << std::setw(8) << "policy" << std::setw(16)
              << "ns/request" << std::setw(13) << "hit rate" << std::setw(14) << "evictions"
              << '\n';

    for (std::size_t capacity : capacities) {
        const auto requests = makeRequests(capacity, requestsPerRun, seed);
        printRow(capacity, "LRU", run<LRUPolicy<int>>(capacity, requests));
        printRow(capacity, "FIFO", run<FIFOPolicy<int>>(capacity, requests));
    }
    return 0;
}
