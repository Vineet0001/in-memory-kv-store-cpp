#pragma once

#include <string>

#include "list_order_policy.hpp"

// First In, First Out: accesses do not change the order, so the key at the
// back is simply the oldest inserted key. Included to show that policies
// are swappable and to compare hit rates against LRU in the benchmark.
template <typename Key>
class FIFOPolicy : public ListOrderPolicy<Key> {
public:
    void onAccess(const Key&) override {}

    std::string name() const override { return "FIFO"; }
};
