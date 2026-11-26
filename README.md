# In-Memory Key-Value Store with LRU Eviction (C++)

A fixed-capacity in-memory key-value cache written in C++. When the store is full, it evicts the least recently used key. Lookup, insertion and eviction all run in O(1) average time.

The code is split into three layers (storage, eviction policy and the public interface) so that each one can change without touching the others. To show this, the project ships two policies, LRU and FIFO, that plug into the same store.

## How it works

```
                 KVStore  (interface: get / put / remove, enforces capacity)
                /                         \
   Storage<Key, Value>              EvictionPolicy<Key>   (abstract interface)
   unordered_map<Key, Value>                |
                                    ListOrderPolicy<Key>  (shared base)
                                     /                \
                               LRUPolicy           FIFOPolicy
                       (access moves key        (access changes
                        to the front)             nothing)

   ListOrderPolicy keeps:
     unordered_map<Key, Node*>   key -> its node, found in O(1)
     doubly linked list          front = most recent, back = next to evict

     head <-> [d] <-> [a] <-> [c] <-> tail
```

- **Why a hash map plus a doubly linked list?** The hash map finds a key's node in O(1) average time. The doubly linked list can then unlink that node and move it to the front in O(1), because each node knows its neighbours. The least recently used key is always at the back, so eviction is O(1) too, with no scanning.
- **Why sentinel nodes?** The list has a dummy head and a dummy tail, so inserting or removing a node never needs special cases for an empty list or for the first or last node.
- **Why separate layers?** Storage only holds values. The policy only tracks key order and never sees values. `KVStore` only coordinates them. Adding a new policy means writing one small class.

## Complexity

| Operation | Time (average) | Notes |
|---|---|---|
| `get` | O(1) | hash lookup, then move node to front (LRU) |
| `put` (new key) | O(1) | may evict the back node first |
| `put` (existing key) | O(1) | overwrite and refresh |
| `remove` | O(1) | |
| `contains` | O(1) | does not count as an access |
| `keysInOrder` | O(n) | debugging and tests only |

Space is O(capacity). Each key is stored in the value map, the policy's node map and one list node, which costs extra memory in exchange for keeping the layers independent.

## Build and run

Requires a C++17 compiler (g++ or clang++).

```bash
make            # builds the demo, tests and benchmark
make run        # demo: same operations on an LRU and a FIFO store
make test       # runs the test suite
make bench      # runs the benchmark
```

On Windows with MinGW, use `mingw32-make` instead of `make`, or compile directly:

```bash
g++ -std=c++17 -O2 -Iinclude src/main.cpp -o kvstore_demo
g++ -std=c++17 -O2 -Iinclude tests/test_kv_store.cpp -o kvstore_tests
g++ -std=c++17 -O2 -Iinclude bench/benchmark.cpp -o kvstore_bench
```

## Usage

```cpp
#include "kv_store.hpp"
#include "lru_policy.hpp"

KVStore<std::string, int> cache(3, std::make_unique<LRUPolicy<std::string>>());
cache.put("a", 1);
cache.put("b", 2);
cache.put("c", 3);
cache.get("a");      // "a" becomes most recently used
cache.put("d", 4);   // store is full: evicts "b"

auto value = cache.get("b");   // std::nullopt (miss)
```

## Benchmark

`bench/benchmark.cpp` simulates a read-heavy workload with the cache-aside pattern: each request calls `get`, and on a miss calls `put` as if the value had been loaded from a slower source. 80% of requests go to 20% of the keys, and the key space is four times the capacity. The random seed is fixed, so runs are repeatable.

Results from one run (2,000,000 requests per row, `-O2`):

| Capacity | Policy | ns / request | Hit rate |
|---|---|---|---|
| 1,000 | LRU | 66.4 | 68.5% |
| 1,000 | FIFO | 54.5 | 59.7% |
| 10,000 | LRU | 60.2 | 68.3% |
| 10,000 | FIFO | 58.5 | 59.5% |
| 100,000 | LRU | 158.1 | 66.3% |
| 100,000 | FIFO | 145.2 | 58.4% |

Numbers depend on the machine; run `make bench` to get your own.

What the results show:

- **Time per request stays flat from 1,000 to 10,000 entries**, as O(1) operations predict. The jump at 100,000 comes from CPU caches: the working data no longer fits in fast cache memory, so each pointer and hash lookup waits longer on RAM. The number of steps per operation does not change.
- **LRU beats FIFO on hit rate by about 9 points** on this skewed workload, because it keeps recently used hot keys instead of evicting by insertion order.
- **FIFO is slightly faster per request**, since a hit does not move any list node. LRU trades that small cost for the better hit rate.

## Tests

`tests/test_kv_store.cpp` covers misses and hits, LRU eviction order, recency refresh on `get`, overwrite without eviction, FIFO ignoring accesses, `remove`, capacity 1, `contains` not counting as an access, `clear`, invalid arguments and hit-rate stats. The tests use plain assertions with no framework.

## Limitations

- Not thread-safe. Use it from one thread, or protect calls with a mutex.
- No expiry (TTL) and no memory-size limit; capacity is a count of keys.
- `get` returns a copy of the value.
- Keys must be hashable with `std::hash` and default-constructible.

## Project layout

```
include/
  doubly_linked_list.hpp   list with sentinel nodes, owns its nodes
  eviction_policy.hpp      abstract policy interface
  list_order_policy.hpp    shared base: hash map + linked list
  lru_policy.hpp           LRU: access moves key to front
  fifo_policy.hpp          FIFO: access changes nothing
  storage.hpp              key-value storage layer
  kv_store.hpp             public interface and capacity logic
src/main.cpp               demo
tests/test_kv_store.cpp    tests
bench/benchmark.cpp        benchmark
```
