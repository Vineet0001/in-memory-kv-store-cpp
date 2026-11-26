// Small demo: runs the same sequence of operations against an LRU store
// and a FIFO store to show how the eviction policy changes the result.

#include <iostream>
#include <memory>
#include <string>

#include "fifo_policy.hpp"
#include "kv_store.hpp"
#include "lru_policy.hpp"

namespace {

void printOrder(const KVStore<std::string, int>& store) {
    std::cout << "  order (first = safest, last = next to evict): [ ";
    for (const auto& key : store.keysInOrder()) {
        std::cout << key << ' ';
    }
    std::cout << "]\n";
}

void runDemo(std::unique_ptr<EvictionPolicy<std::string>> policy) {
    KVStore<std::string, int> store(3, std::move(policy));
    std::cout << "\n=== " << store.policyName() << " store, capacity " << store.capacity() << " ===\n";

    store.put("a", 1);
    store.put("b", 2);
    store.put("c", 3);
    std::cout << "put a, b, c\n";
    printOrder(store);

    store.get("a");
    std::cout << "get a\n";
    printOrder(store);

    store.put("d", 4);
    std::cout << "put d (store is full, one key must go)\n";
    printOrder(store);

    std::cout << "  contains a? " << (store.contains("a") ? "yes" : "no")
              << " | contains b? " << (store.contains("b") ? "yes" : "no") << '\n';

    const auto& stats = store.stats();
    std::cout << "  hits " << stats.hits << ", misses " << stats.misses
              << ", evictions " << stats.evictions << '\n';
}

}  // namespace

int main() {
    runDemo(std::make_unique<LRUPolicy<std::string>>());
    runDemo(std::make_unique<FIFOPolicy<std::string>>());

    std::cout << "\nLRU kept 'a' because it was read recently and evicted 'b'.\n"
              << "FIFO ignored the read and evicted 'a' because it was inserted first.\n";
    return 0;
}
