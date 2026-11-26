#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "eviction_policy.hpp"
#include "storage.hpp"

struct CacheStats {
    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t evictions = 0;

    double hitRate() const {
        const std::size_t lookups = hits + misses;
        return lookups == 0 ? 0.0 : static_cast<double>(hits) / static_cast<double>(lookups);
    }
};

// The public interface layer. It enforces capacity and keeps the storage
// layer and the eviction policy in sync. It does not know how the policy
// orders keys or how storage keeps values.
//
// Not thread-safe: use it from one thread, or wrap calls in a lock.
template <typename Key, typename Value>
class KVStore {
public:
    KVStore(std::size_t capacity, std::unique_ptr<EvictionPolicy<Key>> policy)
        : capacity_(capacity), policy_(std::move(policy)) {
        if (capacity_ == 0) {
            throw std::invalid_argument("capacity must be greater than 0");
        }
        if (!policy_) {
            throw std::invalid_argument("policy must not be null");
        }
    }

    // Returns a copy of the value, or nothing on a miss.
    // A hit counts as an access, so LRU marks the key as recently used.
    std::optional<Value> get(const Key& key) {
        Value* value = storage_.find(key);
        if (value == nullptr) {
            ++stats_.misses;
            return std::nullopt;
        }
        ++stats_.hits;
        policy_->onAccess(key);
        return *value;
    }

    // Inserts or overwrites. If the key is new and the store is full,
    // the policy's victim is evicted first.
    void put(const Key& key, Value value) {
        if (storage_.contains(key)) {
            storage_.upsert(key, std::move(value));
            policy_->onAccess(key);
            return;
        }
        if (storage_.size() >= capacity_) {
            evictOne();
        }
        storage_.upsert(key, std::move(value));
        policy_->onInsert(key);
    }

    // Returns true if the key existed.
    bool remove(const Key& key) {
        if (!storage_.erase(key)) {
            return false;
        }
        policy_->onRemove(key);
        return true;
    }

    // Checks for a key without counting as an access.
    bool contains(const Key& key) const { return storage_.contains(key); }

    void clear() {
        storage_.clear();
        policy_->clear();
    }

    std::size_t size() const { return storage_.size(); }
    std::size_t capacity() const { return capacity_; }
    const CacheStats& stats() const { return stats_; }
    std::vector<Key> keysInOrder() const { return policy_->keysInOrder(); }
    std::string policyName() const { return policy_->name(); }

private:
    void evictOne() {
        std::optional<Key> victim = policy_->selectVictim();
        if (!victim) {
            return;
        }
        storage_.erase(*victim);
        policy_->onRemove(*victim);
        ++stats_.evictions;
    }

    std::size_t capacity_;
    std::unique_ptr<EvictionPolicy<Key>> policy_;
    Storage<Key, Value> storage_;
    CacheStats stats_;
};
