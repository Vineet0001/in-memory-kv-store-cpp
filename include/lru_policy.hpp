#pragma once

#include <string>

#include "list_order_policy.hpp"

// Least Recently Used: every read or overwrite moves the key to the front,
// so the key at the back is the one unused for the longest time.
template <typename Key>
class LRUPolicy : public ListOrderPolicy<Key> {
public:
    void onAccess(const Key& key) override { this->moveToFront(key); }

    std::string name() const override { return "LRU"; }
};
