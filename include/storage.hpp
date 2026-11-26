#pragma once

#include <cstddef>
#include <unordered_map>
#include <utility>

// The storage layer: holds the actual key-value pairs and nothing else.
// It knows nothing about capacity or eviction order.
template <typename Key, typename Value>
class Storage {
public:
    // Pointer to the stored value, or nullptr if the key is missing.
    // O(1) average.
    Value* find(const Key& key) {
        auto it = map_.find(key);
        return it == map_.end() ? nullptr : &it->second;
    }

    bool contains(const Key& key) const { return map_.find(key) != map_.end(); }

    // Inserts a new pair or overwrites an existing value. O(1) average.
    void upsert(const Key& key, Value value) { map_.insert_or_assign(key, std::move(value)); }

    // Returns true if the key was present. O(1) average.
    bool erase(const Key& key) { return map_.erase(key) > 0; }

    std::size_t size() const { return map_.size(); }

    void clear() { map_.clear(); }

private:
    std::unordered_map<Key, Value> map_;
};
