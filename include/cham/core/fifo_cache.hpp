#pragma once
#include "cham/core/ListBackedCache.hpp"
#include <cstddef>

namespace cham::core {

// First In, First Out: the entry that entered the cache first is evicted first.
// Reading or updating an entry never changes its position.
class FifoCache final : public ListBackedCache {
public:
    explicit FifoCache(std::size_t capacity) : ListBackedCache(capacity) {}
    [[nodiscard]] PolicyType policy() const override { return PolicyType::FIFO; }

protected:
    void onHit(Node*) noexcept override {}
};
} // namespace cham::core
