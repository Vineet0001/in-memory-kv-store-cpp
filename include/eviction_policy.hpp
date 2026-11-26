#pragma once

#include <optional>
#include <string>
#include <vector>

// The eviction policy layer. It only tracks keys and decides which key
// leaves when the store is full. It never sees values.
//
// KVStore talks to a policy only through this interface, so a new policy
// (LRU, FIFO, or anything else) can be added without touching the store
// or the storage layer.
template <typename Key>
class EvictionPolicy {
public:
    virtual ~EvictionPolicy() = default;

    // A new key was added to the store.
    virtual void onInsert(const Key& key) = 0;

    // An existing key was read or overwritten.
    virtual void onAccess(const Key& key) = 0;

    // A key left the store (removed by the user or evicted).
    virtual void onRemove(const Key& key) = 0;

    // The key that should be evicted next, or nothing if no keys are tracked.
    virtual std::optional<Key> selectVictim() const = 0;

    virtual void clear() = 0;

    // Keys in policy order, first = safest from eviction,
    // last = next to be evicted. O(n); for debugging and tests.
    virtual std::vector<Key> keysInOrder() const = 0;

    virtual std::string name() const = 0;
};
