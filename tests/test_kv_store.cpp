// Plain assertion-based tests, no framework needed.
// Build and run with: make test

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "fifo_policy.hpp"
#include "kv_store.hpp"
#include "lru_policy.hpp"

namespace {

int failures = 0;
int checks = 0;

#define CHECK(condition)                                                            \
    do {                                                                            \
        ++checks;                                                                   \
        if (!(condition)) {                                                         \
            ++failures;                                                             \
            std::cerr << "FAILED: " #condition " (line " << __LINE__ << ")\n";      \
        }                                                                           \
    } while (0)

using Keys = std::vector<std::string>;

KVStore<std::string, int> makeLRU(std::size_t capacity) {
    return KVStore<std::string, int>(capacity, std::make_unique<LRUPolicy<std::string>>());
}

KVStore<std::string, int> makeFIFO(std::size_t capacity) {
    return KVStore<std::string, int>(capacity, std::make_unique<FIFOPolicy<std::string>>());
}

void testMissingKeyReturnsNothing() {
    auto store = makeLRU(2);
    CHECK(!store.get("missing").has_value());
    CHECK(store.stats().misses == 1);
}

void testPutThenGet() {
    auto store = makeLRU(2);
    store.put("a", 1);
    auto value = store.get("a");
    CHECK(value.has_value() && *value == 1);
    CHECK(store.size() == 1);
}

void testLRUEvictsLeastRecentlyUsed() {
    auto store = makeLRU(2);
    store.put("a", 1);
    store.put("b", 2);
    store.put("c", 3);  // evicts a
    CHECK(!store.contains("a"));
    CHECK(store.contains("b") && store.contains("c"));
    CHECK(store.stats().evictions == 1);
}

void testGetRefreshesRecency() {
    auto store = makeLRU(2);
    store.put("a", 1);
    store.put("b", 2);
    store.get("a");     // a becomes most recent
    store.put("c", 3);  // evicts b, not a
    CHECK(store.contains("a"));
    CHECK(!store.contains("b"));
    CHECK((store.keysInOrder() == Keys{"c", "a"}));
}

void testOverwriteUpdatesValueWithoutEviction() {
    auto store = makeLRU(2);
    store.put("a", 1);
    store.put("b", 2);
    store.put("a", 10);  // overwrite, also refreshes a
    CHECK(store.size() == 2);
    CHECK(store.stats().evictions == 0);
    CHECK(*store.get("a") == 10);
    store.put("c", 3);   // b is now least recent
    CHECK(!store.contains("b"));
}

void testFIFOIgnoresAccess() {
    auto store = makeFIFO(2);
    store.put("a", 1);
    store.put("b", 2);
    store.get("a");     // no effect on FIFO order
    store.put("c", 3);  // evicts a, the oldest insert
    CHECK(!store.contains("a"));
    CHECK(store.contains("b") && store.contains("c"));
}

void testRemoveFreesSpace() {
    auto store = makeLRU(2);
    store.put("a", 1);
    store.put("b", 2);
    CHECK(store.remove("a"));
    CHECK(!store.remove("a"));  // already gone
    store.put("c", 3);          // fits without eviction
    CHECK(store.stats().evictions == 0);
    CHECK((store.keysInOrder() == Keys{"c", "b"}));
}

void testCapacityOne() {
    auto store = makeLRU(1);
    store.put("a", 1);
    store.put("b", 2);
    CHECK(!store.contains("a"));
    CHECK(*store.get("b") == 2);
    CHECK(store.size() == 1);
}

void testContainsDoesNotCountAsAccess() {
    auto store = makeLRU(2);
    store.put("a", 1);
    store.put("b", 2);
    CHECK(store.contains("a"));  // peek only
    store.put("c", 3);           // a is still least recent
    CHECK(!store.contains("a"));
}

void testClearEmptiesEverything() {
    auto store = makeLRU(3);
    store.put("a", 1);
    store.put("b", 2);
    store.clear();
    CHECK(store.size() == 0);
    CHECK(store.keysInOrder().empty());
    store.put("c", 3);
    CHECK(*store.get("c") == 3);
}

void testInvalidArgumentsThrow() {
    bool threwOnZero = false;
    try {
        makeLRU(0);
    } catch (const std::invalid_argument&) {
        threwOnZero = true;
    }
    CHECK(threwOnZero);

    bool threwOnNull = false;
    try {
        KVStore<std::string, int> store(2, nullptr);
    } catch (const std::invalid_argument&) {
        threwOnNull = true;
    }
    CHECK(threwOnNull);
}

void testHitRate() {
    auto store = makeLRU(2);
    store.put("a", 1);
    store.get("a");
    store.get("a");
    store.get("x");
    CHECK(store.stats().hits == 2);
    CHECK(store.stats().misses == 1);
    const double rate = store.stats().hitRate();
    CHECK(rate > 0.66 && rate < 0.67);
}

}  // namespace

int main() {
    testMissingKeyReturnsNothing();
    testPutThenGet();
    testLRUEvictsLeastRecentlyUsed();
    testGetRefreshesRecency();
    testOverwriteUpdatesValueWithoutEviction();
    testFIFOIgnoresAccess();
    testRemoveFreesSpace();
    testCapacityOne();
    testContainsDoesNotCountAsAccess();
    testClearEmptiesEverything();
    testInvalidArgumentsThrow();
    testHitRate();

    if (failures == 0) {
        std::cout << "All " << checks << " checks passed.\n";
        return 0;
    }
    std::cerr << failures << " of " << checks << " checks failed.\n";
    return 1;
}
