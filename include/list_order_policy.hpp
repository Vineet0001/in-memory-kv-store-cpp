#pragma once

#include <optional>
#include <unordered_map>
#include <vector>

#include "doubly_linked_list.hpp"
#include "eviction_policy.hpp"

// Shared base for policies that keep keys in a single ordered list:
// new keys go to the front, the victim is always the key at the back.
//
// It pairs the list with a hash map from key to list node. The map finds a
// key's node in O(1) average time, and the list can then move or remove
// that node in O(1). Neither structure alone gives O(1) for every operation.
//
// LRU and FIFO differ only in what an access does, so subclasses
// implement onAccess and inherit everything else.
template <typename Key>
class ListOrderPolicy : public EvictionPolicy<Key> {
public:
    void onInsert(const Key& key) override {
        auto it = nodes_.find(key);
        if (it != nodes_.end()) {
            order_.moveToFront(it->second);
            return;
        }
        nodes_.emplace(key, order_.pushFront(key));
    }

    void onRemove(const Key& key) override {
        auto it = nodes_.find(key);
        if (it == nodes_.end()) {
            return;
        }
        order_.erase(it->second);
        nodes_.erase(it);
    }

    std::optional<Key> selectVictim() const override {
        const auto* last = order_.back();
        if (last == nullptr) {
            return std::nullopt;
        }
        return last->key;
    }

    void clear() override {
        nodes_.clear();
        order_.clear();
    }

    std::vector<Key> keysInOrder() const override {
        std::vector<Key> keys;
        keys.reserve(order_.size());
        order_.forEach([&keys](const Key& key) { keys.push_back(key); });
        return keys;
    }

protected:
    void moveToFront(const Key& key) {
        auto it = nodes_.find(key);
        if (it != nodes_.end()) {
            order_.moveToFront(it->second);
        }
    }

private:
    using Node = typename DoublyLinkedList<Key>::Node;

    DoublyLinkedList<Key> order_;               // front = newest / most recent
    std::unordered_map<Key, Node*> nodes_;      // key -> its node in order_ (not owning)
};
